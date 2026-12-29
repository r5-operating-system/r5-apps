/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * One call to a server. Every function here waits for the network, so none
 * is for the thread of a window (Courier.h).
 */
#ifndef NET_H
#define NET_H


#include <DataIO.h>
#include <Message.h>
#include <String.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>


// The body of a call: a JSON object, written with BJsonTextWriter.
class JsonText {
public:
								JsonText();
								~JsonText();

			void				Add(const char* name, const char* text);
			void				Add(const char* name, bool value);
			void				Add(const char* name,
									const std::vector<BString>& texts);
			void				AddDescriptions(const char* name,
									const std::vector<std::pair<BString,
										BString>>& ids);
				// [{"id": ..., "description": ...}, ...]
			BString				Finish();

private:
			struct Data;
			std::unique_ptr<Data> fData;
};


struct Call {
	const char*			method = "GET";
	BString				path;
		// with "/" first, and the query
	BString				body;
	BString				type;
		// of the body; "application/json" when empty
	std::shared_ptr<BMallocIO> data;
		// a body that is no text, in place of "body"
	BString				key;
		// the same for every try to do one thing: the server does it once
	bigtime_t			timeout = 30000000;
	std::function<bool(const char* data, size_t size)> stream;
		// gets the answer while it comes; false ends the call. The timeout
		// is then how long it may be silent.

						Call(const char* path) : path(path) {}
						Call(const char* method, const char* path)
							: method(method), path(path) {}
};


struct Answer {
	status_t			status = B_OK;
		// B_OK when the server did what was asked. Another value with a code
		// of 0: it is not known whether the call arrived.
	int32				code = 0;
	BMessage			json;
	BString				error;
		// what the server says about it
	BString				older;
	BString				newer;
		// the ids for the pages after and before this one
	BString				date;
		// what time it is at the server, as it says that

	bool				IsOk() const { return status == B_OK; }
	bool				MayHaveArrived() const;
};


// Calls the server at "address" ("https://server", nothing behind it) with
// the token, and that server only: a redirect is not followed.
Answer		call_address(const BString& address, const char* token,
				const Call& call, int32* cancelled);

// The same with the server and the token of an account, out of the key
// store.
Answer		call_server(const BString& account, const Call& call,
				int32* cancelled);
BString		account_server(const BString& account);

// Gets a picture, without a token. "server" as in is_picture_address().
status_t	load_picture_data(const BString& address, const BString& server,
				int32* cancelled, BMallocIO* data);

// The size in pixels out of the first bytes of a PNG, JPEG, GIF or WebP file.
// False for anything else.
bool		read_picture_size(const uint8* data, size_t size, uint32* width,
				uint32* height);

// The parts of a body with a file: "multipart/form-data".
status_t	add_file(Call* call, const char* path, const char* mimeType);

// Not to be guessed, and never the same twice; "" when that is not possible.
BString		random_text();

BString		error_text(const Answer& answer);
	// for a person; "" when there is nothing better than "Network error"


#endif	// NET_H
