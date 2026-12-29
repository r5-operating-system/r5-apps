/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Calls to a server, over BHttpRequest, in the way of libr5online's own.
 */


#include "Net.h"

#include <File.h>
#include <HttpHeaders.h>
#include <HttpRequest.h>
#include <HttpResult.h>
#include <Json.h>
#include <JsonTextWriter.h>
#include <OS.h>
#include <Url.h>
#include <UrlProtocolRoster.h>

#include <OnlineAccounts.h>
#include <R5Security.h>

#include <string.h>

#include <new>

#include "Checks.h"


using namespace BPrivate::Network;
using BSecurityKit::BRandom;
using BSecurityKit::BSecureBuffer;


static const size_t kLargestAnswer = 4 * 1024 * 1024;
static const size_t kLargestPicture = 8 * 1024 * 1024;
static const off_t kLargestFile = 200 * 1024 * 1024;
static const bigtime_t kPictureTimeout = 30000000;
static const bigtime_t kCancelInterval = 200000;
static const int32 kMostRedirects = 3;


// #pragma mark - JsonText


struct JsonText::Data {
	BMallocIO		text;
	BJsonTextWriter	writer;

	Data() : writer(&text) {}
};


JsonText::JsonText()
	:
	fData(new Data)
{
	fData->writer.WriteObjectStart();
}


JsonText::~JsonText()
{
}


void
JsonText::Add(const char* name, const char* text)
{
	fData->writer.WriteObjectName(name);
	fData->writer.WriteString(text);
}


void
JsonText::Add(const char* name, bool value)
{
	fData->writer.WriteObjectName(name);
	fData->writer.WriteBoolean(value);
}


void
JsonText::Add(const char* name, const std::vector<BString>& texts)
{
	fData->writer.WriteObjectName(name);
	fData->writer.WriteArrayStart();
	for (size_t i = 0; i < texts.size(); i++)
		fData->writer.WriteString(texts[i]);
	fData->writer.WriteArrayEnd();
}


void
JsonText::AddDescriptions(const char* name,
	const std::vector<std::pair<BString, BString>>& ids)
{
	fData->writer.WriteObjectName(name);
	fData->writer.WriteArrayStart();
	for (size_t i = 0; i < ids.size(); i++) {
		fData->writer.WriteObjectStart();
		Add("id", ids[i].first.String());
		Add("description", ids[i].second.String());
		fData->writer.WriteObjectEnd();
	}
	fData->writer.WriteArrayEnd();
}


BString
JsonText::Finish()
{
	fData->writer.WriteObjectEnd();
	fData->writer.Complete();
	return BString(static_cast<const char*>(fData->text.Buffer()),
		fData->text.BufferLength());
}


// #pragma mark - the request


static void
wipe(BString& text)
{
	const int32 length = text.Length();
	if (length > 0) {
		BSecureBuffer::WipeMemory(text.LockBuffer(length), length);
		text.UnlockBuffer(0);
	}
}


namespace {


class LimitedIO : public BMallocIO {
public:
	LimitedIO(size_t limit,
		const std::function<bool(const char*, size_t)>* stream = NULL)
		:
		last(system_time()),
		fLimit(limit),
		fStream(stream),
		fTooLong(0)
	{
		SetBlockSize(65536);
	}

	virtual ssize_t WriteAt(off_t position, const void* buffer, size_t size)
	{
		atomic_set64(&last, system_time());
		if (fStream != NULL) {
			if (atomic_get(&fTooLong) != 0)
				return B_CANCELED;
			if (!(*fStream)(static_cast<const char*>(buffer), size)) {
				atomic_set(&fTooLong, 1);
				return B_CANCELED;
			}
			return size;
		}
		if (position < 0 || size > fLimit
			|| position > (off_t)(fLimit - size)) {
			atomic_set(&fTooLong, 1);
			return B_NO_MEMORY;
		}
		return BMallocIO::WriteAt(position, buffer, size);
	}

	virtual ssize_t Write(const void* buffer, size_t size)
	{
		return fStream != NULL ? WriteAt(0, buffer, size)
			: BMallocIO::Write(buffer, size);
	}

	bool TooLong()
	{
		return atomic_get(&fTooLong) != 0;
	}

	int64			last;

private:
	const size_t	fLimit;
	const std::function<bool(const char*, size_t)>* const fStream;
	int32			fTooLong;
};


}	// namespace


// Runs the request and deletes it. The status is that of the way there and
// back; what the server said is in "_code" and "_headers".
static status_t
run(BHttpRequest* http, LimitedIO& answer, bigtime_t timeout, bool stream,
	int32* cancelled, int32* _code, BHttpHeaders* _headers)
{
	*_code = 0;
	http->SetFollowLocation(false);
	http->SetUserAgent("Postan");
	const thread_id thread = http->Run();
	if (thread < 0) {
		delete http;
		return thread;
	}
	status_t stopped = B_OK;
	const bigtime_t start = system_time();
	while (true) {
		const bigtime_t from = stream ? atomic_get64(&answer.last) : start;
		if (system_time() - from >= timeout)
			stopped = B_TIMED_OUT;
		else if (cancelled != NULL && atomic_get(cancelled) != 0)
			stopped = B_CANCELED;
		else if (answer.TooLong())
			stopped = stream ? B_CANCELED : B_BAD_DATA;
		if (stopped != B_OK) {
			http->Stop();
			wait_for_thread(thread, NULL);
			break;
		}
		const status_t waited = wait_for_thread_etc(thread,
			B_RELATIVE_TIMEOUT, kCancelInterval, NULL);
		if (waited != B_TIMED_OUT && waited != B_WOULD_BLOCK
			&& waited != B_INTERRUPTED) {
			break;
		}
	}
	const status_t sent = http->Status();
	const BHttpResult& result
		= dynamic_cast<const BHttpResult&>(http->Result());
	*_code = result.StatusCode();
	*_headers = result.Headers();
	delete http;
	if (stopped != B_OK) {
		// the code of an answer that did not come whole says nothing
		*_code = 0;
		return stopped;
	}
	if (answer.TooLong())
		return B_BAD_DATA;
	if (*_code == 0)
		return sent != B_OK ? sent : B_ERROR;
	return B_OK;
}


static BHttpRequest*
make_request(const BString& address, BDataIO* output)
{
	const BUrl url(address, false);
	if (!url.IsValid())
		return NULL;
	BUrlRequest* const request = BUrlProtocolRoster::MakeRequest(url, output,
		NULL, NULL);
	BHttpRequest* const http = dynamic_cast<BHttpRequest*>(request);
	if (http == NULL)
		delete request;
	return http;
}


// The value of "name" in the address of the page "relation":
// <https://.../?max_id=12>; rel="next", <...>; rel="prev"
static BString
page_id(const char* link, const char* relation, const char* name)
{
	BString wanted("rel=\"");
	wanted << relation << '"';
	while (link != NULL) {
		const char* const start = strchr(link, '<');
		const char* const end = start != NULL ? strchr(start, '>') : NULL;
		if (end == NULL)
			break;
		const char* const next = strchr(end, '<');
		const BString rest(end, next != NULL ? next - end : strlen(end));
		if (rest.FindFirst(wanted) >= 0) {
			const BString address(start + 1, end - start - 1);
			BString key(name);
			key << '=';
			int32 at = address.FindFirst('?');
			while (at >= 0) {
				at++;
				if (address.FindFirst(key, at) == at) {
					const char* const value = address.String() + at
						+ key.Length();
					const BString id(value, strcspn(value, "&#"));
					return is_id(id) ? id : "";
				}
				at = address.FindFirst('&', at);
			}
			return "";
		}
		link = next;
	}
	return "";
}


bool
Answer::MayHaveArrived() const
{
	// an error of the server itself, or of what stands before it, says
	// nothing about how far it came; and with a code that says "done" and a
	// text that is broken it did arrive
	return status != B_OK && (code == 0 || (code >= 200 && code < 300)
		|| code == 408 || code >= 500);
}


Answer
call_address(const BString& address, const char* token, const Call& call,
	int32* cancelled)
{
	Answer answer;
	BString whole(address);
	whole << call.path;
	const bool stream = (bool)call.stream;
	LimitedIO output(kLargestAnswer, stream ? &call.stream : NULL);
	BHttpRequest* const http = make_request(whole, &output);
	if (http == NULL) {
		answer.status = B_BAD_VALUE;
		return answer;
	}

	BHttpHeaders headers;
	headers.AddHeader("Accept",
		stream ? "text/event-stream" : "application/json");
	if (token != NULL) {
		BString value("Bearer ");
		value << token;
		headers.AddHeader("Authorization", value);
		wipe(value);
	}
	if (!call.key.IsEmpty())
		headers.AddHeader("Idempotency-Key", call.key);
	http->SetMethod(call.method);
	if (strcmp(call.method, "POST") == 0 || strcmp(call.method, "PUT") == 0) {
		// the request deletes the BMemoryIO, and the bytes stay ours
		const char* const text = call.body.IsEmpty() ? "{}"
			: call.body.String();
		const void* const bytes = call.data != NULL ? call.data->Buffer()
			: text;
		const size_t size = call.data != NULL ? call.data->BufferLength()
			: strlen(text);
		http->AdoptInputData(new BMemoryIO(bytes, size), size);
		headers.AddHeader("Content-Type", call.type.IsEmpty()
			? "application/json" : call.type.String());
	}
	http->SetHeaders(headers);

	BHttpHeaders got;
	answer.status = run(http, output, call.timeout, stream, cancelled,
		&answer.code, &got);
	if (answer.status != B_OK || stream) {
		if (answer.status == B_OK && answer.code != 200)
			answer.status = B_ERROR;
		return answer;
	}

	answer.date = clean_line(got["Date"], 40);
	answer.older = page_id(got["Link"], "next", "max_id");
	answer.newer = page_id(got["Link"], "prev", "min_id");
	const bool good = answer.code >= 200 && answer.code < 300;
	if (output.BufferLength() > 0) {
		output.Seek(0, SEEK_END);
		const status_t parsed = output.Write("", 1) != 1 ? B_BAD_DATA
			: BPrivate::BJson::Parse(static_cast<const char*>(output.Buffer()),
				answer.json);
		if (parsed != B_OK) {
			answer.json.MakeEmpty();
			if (good) {
				answer.status = B_BAD_DATA;
				return answer;
			}
		}
	}
	if (!good) {
		answer.error = clean_line(answer.json.GetString("error", ""), 300);
		answer.status = answer.code == 401 || answer.code == 403
			? B_NOT_ALLOWED
			: answer.code == 404 || answer.code == 410 ? B_ENTRY_NOT_FOUND
			: answer.code == 429 || answer.code == 503 ? B_BUSY : B_ERROR;
	}
	return answer;
}


Answer
call_server(const BString& account, const Call& call, int32* cancelled)
{
	Answer answer;
	BString address;
	BString token;
	answer.status = r5_online_get_server_token(account,
		B_ONLINE_SERVICE_SOCIAL, &address, &token);
	if (answer.status != B_OK) {
		// signed out, or the key store is locked: nothing was sent
		answer.code = 401;
		return answer;
	}
	answer = call_address(address, token, call, cancelled);
	wipe(token);
	return answer;
}


BString
account_server(const BString& account)
{
	BString address;
	BString token;
	if (r5_online_get_server_token(account, B_ONLINE_SERVICE_SOCIAL, &address,
			&token) != B_OK) {
		return "";
	}
	wipe(token);
	return address;
}


BString
error_text(const Answer& answer)
{
	return answer.code != 0 ? answer.error : BString();
}


// #pragma mark - pictures


status_t
load_picture_data(const BString& address, const BString& server,
	int32* cancelled, BMallocIO* data)
{
	BString next(address);
	for (int32 i = 0; i <= kMostRedirects; i++) {
		if (!is_picture_address(next, server))
			return B_NOT_ALLOWED;
		LimitedIO output(kLargestPicture);
		BHttpRequest* const http = make_request(next, &output);
		if (http == NULL)
			return B_BAD_VALUE;
		BHttpHeaders headers;
		headers.AddHeader("Accept",
			"image/png, image/jpeg, image/gif, image/webp");
		http->SetHeaders(headers);
		int32 code;
		BHttpHeaders got;
		const status_t status = run(http, output, kPictureTimeout, false,
			cancelled, &code, &got);
		if (status != B_OK)
			return status;
		if (code >= 300 && code < 400) {
			const BString location(got["Location"]);
			next = BUrl(BUrl(next, false), location).UrlString();
			continue;
		}
		if (code != 200)
			return code >= 500 || code == 429 ? B_BUSY : B_ENTRY_NOT_FOUND;
		const ssize_t written = data->WriteAt(0, output.Buffer(),
			output.BufferLength());
		return written == (ssize_t)output.BufferLength() ? B_OK : B_NO_MEMORY;
	}
	return B_NOT_ALLOWED;
}


static uint32
big(const uint8* data, int32 count)
{
	uint32 value = 0;
	for (int32 i = 0; i < count; i++)
		value = value << 8 | data[i];
	return value;
}


static uint32
little(const uint8* data, int32 count)
{
	uint32 value = 0;
	while (count-- > 0)
		value = value << 8 | data[count];
	return value;
}


bool
read_picture_size(const uint8* data, size_t size, uint32* width,
	uint32* height)
{
	static const uint8 kPng[] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a,
		0x0a };
	if (size >= 24 && memcmp(data, kPng, 8) == 0
		&& memcmp(data + 12, "IHDR", 4) == 0) {
		*width = big(data + 16, 4);
		*height = big(data + 20, 4);
	} else if (size >= 10 && (memcmp(data, "GIF87a", 6) == 0
			|| memcmp(data, "GIF89a", 6) == 0)) {
		*width = little(data + 6, 2);
		*height = little(data + 8, 2);
	} else if (size >= 30 && memcmp(data, "RIFF", 4) == 0
		&& memcmp(data + 8, "WEBP", 4) == 0) {
		if (memcmp(data + 12, "VP8 ", 4) == 0) {
			*width = little(data + 26, 2) & 0x3fff;
			*height = little(data + 28, 2) & 0x3fff;
		} else if (memcmp(data + 12, "VP8L", 4) == 0) {
			const uint32 bits = little(data + 21, 4);
			*width = (bits & 0x3fff) + 1;
			*height = (bits >> 14 & 0x3fff) + 1;
		} else if (memcmp(data + 12, "VP8X", 4) == 0) {
			*width = little(data + 24, 3) + 1;
			*height = little(data + 27, 3) + 1;
		} else
			return false;
	} else if (size >= 4 && data[0] == 0xff && data[1] == 0xd8) {
		size_t at = 2;
		while (true) {
			if (at + 9 > size || data[at] != 0xff)
				return false;
			const uint8 marker = data[at + 1];
			if (marker == 0xff) {
				at++;
				continue;
			}
			if (marker == 0x01 || (marker >= 0xd0 && marker <= 0xd7)) {
				at += 2;
				continue;
			}
			if (marker == 0xd9 || marker == 0xda)
				return false;
			if (marker >= 0xc0 && marker <= 0xcf && marker != 0xc4
				&& marker != 0xc8 && marker != 0xcc) {
				*height = big(data + at + 5, 2);
				*width = big(data + at + 7, 2);
				break;
			}
			at += 2 + big(data + at + 2, 2);
		}
	} else
		return false;
	return width[0] > 0 && height[0] > 0;
}


// #pragma mark - files


BString
random_text()
{
	uint32 numbers[4];
	if (BRandom::Fill(numbers, sizeof(numbers)) != B_OK)
		return "";
	BString text;
	text.SetToFormat("postan-%08" B_PRIx32 "%08" B_PRIx32 "%08" B_PRIx32
		"%08" B_PRIx32, numbers[0], numbers[1], numbers[2], numbers[3]);
	return text;
}


status_t
add_file(Call* call, const char* path, const char* mimeType)
{
	BFile file(path, B_READ_ONLY);
	status_t status = file.InitCheck();
	off_t size = 0;
	if (status == B_OK)
		status = file.GetSize(&size);
	if (status != B_OK)
		return status;
	if (size == 0 || size > kLargestFile)
		return B_FILE_ERROR;

	const BString boundary = random_text();
	if (boundary.IsEmpty())
		return B_ERROR;
	// The file's own name is nobody's business.
	BString head;
	head << "--" << boundary << "\r\nContent-Disposition: form-data; "
		"name=\"file\"; filename=\"file\"\r\nContent-Type: " << mimeType
		<< "\r\n\r\n";
	BString tail;
	tail << "\r\n--" << boundary << "--\r\n";

	std::shared_ptr<BMallocIO> data = std::make_shared<BMallocIO>();
	status = data->SetSize(head.Length() + size + tail.Length());
	if (status != B_OK)
		return status;
	data->WriteAt(0, head.String(), head.Length());
	char* const bytes = static_cast<char*>(const_cast<void*>(data->Buffer()))
		+ head.Length();
	const ssize_t read = file.ReadAt(0, bytes, size);
	if (read != size)
		return read < 0 ? read : B_FILE_ERROR;
	memcpy(bytes + size, tail.String(), tail.Length());
	call->data = data;
	call->type = "multipart/form-data; boundary=";
	call->type << boundary;
	return B_OK;
}
