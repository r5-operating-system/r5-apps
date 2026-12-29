/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What Postan asks of a server, in the words of Mastodon's interface.
 */


#include "Client.h"

#include <Json.h>
#include <OS.h>

#include <stdio.h>
#include <string.h>

#include "Checks.h"


static const int32 kPageSize = 40;
static const int32 kMostPages = 5;
static const int32 kMostInPage = 200;
static const int32 kMostNames = 100;
static const size_t kLongestSource = 1024 * 1024;
static const size_t kLongestLine = 1024 * 1024;
static const bigtime_t kUploadTimeout = 10 * 60 * 1000000LL;
static const bigtime_t kKeyLife = 30 * 60 * 1000000LL;
	// a server forgets an Idempotency-Key, Mastodon after an hour
static const bigtime_t kSilence = 90 * 1000000LL;


static BString
with_value(const char* path, const char* name, const BString& value)
{
	BString whole(path);
	whole << (strchr(path, '?') != NULL ? '&' : '?') << name << '='
		<< encode_address_part(value);
	return whole;
}


static void
read_names(const BMessage& json, std::vector<BString>* names)
{
	each_in_list(json, kMostNames, [&](const BMessage& item) {
		BString name = clean_line(item.GetString("name", ""), 300);
		name.RemoveFirst("#");
		if (!name.IsEmpty())
			names->push_back(name);
	});
}


static void
read_people(const BMessage& json, std::vector<PersonRef>* people)
{
	each_in_list(json, kMostInPage, [&](const BMessage& item) {
		BMessage inside;
		const PersonRef person = read_person(
			item.FindMessage("account", &inside) == B_OK ? inside : item);
		if (person != NULL)
			people->push_back(person);
	});
}


static void
read_posts(const BMessage& json, std::vector<PostRef>* posts)
{
	each_in_list(json, kMostInPage, [&](const BMessage& item) {
		const PostRef post = read_post(item);
		if (post != NULL)
			posts->push_back(post);
	});
}


Answer
load_account(Account* account, int32* cancelled)
{
	account->serverAddress = account_server(account->id);
	Answer who = call_server(account->id,
		Call("/api/v1/accounts/verify_credentials"), cancelled);
	if (!who.IsOk())
		return who;
	account->me = read_person(who.json);
	if (account->me == NULL) {
		who.status = B_BAD_DATA;
		return who;
	}
	BMessage source;
	if (who.json.FindMessage("source", &source) == B_OK) {
		const char* const visibility = source.GetString("privacy", "");
		for (int32 i = VISIBLE_PUBLIC; i <= VISIBLE_DIRECT; i++) {
			if (strcmp(visibility, visibility_name((post_visibility)i)) == 0)
				account->visibility = (post_visibility)i;
		}
		account->sensitive = source.GetBool("sensitive", false);
		account->language = clean_line(source.GetString("language", ""), 20);
	}
	Answer answer = call_server(account->id, Call("/api/v2/instance"),
		cancelled);
	if (answer.IsOk())
		account->limits.Read(answer.json);
	answer = call_server(account->id, Call("/api/v1/lists"), cancelled);
	if (answer.IsOk()) {
		account->feeds.clear();
		each_in_list(answer.json, kMostNames, [&](const BMessage& item) {
			FeedName feed;
			feed.id = item.GetString("id", "");
			feed.name = clean_line(item.GetString("title", ""), 300);
			if (is_id(feed.id) && !feed.name.IsEmpty())
				account->feeds.push_back(feed);
		});
	}
	answer = call_server(account->id, Call("/api/v1/followed_tags?limit=100"),
		cancelled);
	if (answer.IsOk()) {
		account->tags.clear();
		read_names(answer.json, &account->tags);
	}
	answer = call_server(account->id,
		Call("/api/v1/markers?timeline[]=notifications"), cancelled);
	BMessage marker;
	if (answer.IsOk()
		&& answer.json.FindMessage("notifications", &marker) == B_OK) {
		const char* const id = marker.GetString("last_read_id", "");
		if (is_id(id))
			account->readUpTo = id;
	}
	account->loaded = true;
	return who;
}


static void
read_page(Page* page, page_kind kind)
{
	const BMessage& json = page->answer.json;
	switch (kind) {
		case PAGE_POSTS:
			read_posts(json, &page->posts);
			break;
		case PAGE_NOTIFICATIONS:
			read_notifications(json, &page->notifications);
			break;
		case PAGE_CONVERSATIONS:
			each_in_list(json, kMostInPage, [&](const BMessage& item) {
				Conversation conversation;
				if (read_conversation(item, &conversation))
					page->conversations.push_back(conversation);
			});
			break;
		case PAGE_TAGS:
			read_names(json, &page->tags);
			break;
		case PAGE_PEOPLE:
			read_people(json, &page->people);
			break;
	}
	page->answer.json.MakeEmpty();
}


Page
load_page(const BString& account, const char* path, page_kind kind,
	int32* cancelled)
{
	Page page;
	page.answer = call_server(account, Call(path), cancelled);
	if (page.answer.IsOk())
		read_page(&page, kind);
	return page;
}


Page
load_newer(const BString& account, const char* path, page_kind kind,
	const BString& newest, int32* cancelled)
{
	Page all;
	BString from(newest);
	for (int32 i = 0; i < kMostPages; i++) {
		// "min_id" gives the ones right after it, so nothing is skipped
		Page page = load_page(account, with_value(path, "min_id", from), kind,
			cancelled);
		if (!page.answer.IsOk()) {
			// what came before the trouble is good
			if (i == 0)
				return page;
			break;
		}
		all.answer = page.answer;
		all.posts.insert(all.posts.begin(), page.posts.begin(),
			page.posts.end());
		const BString last = page.posts.empty() ? BString()
			: page.posts.front()->timelineId;
		if ((int32)page.posts.size() < kPageSize
			|| compare_ids(last, from) <= 0) {
			break;
		}
		from = last;
	}
	return all;
}


Page
load_notifications(const BString& account, bool mentions,
	const BString& older, int32* cancelled)
{
	Page page;
	for (int32 version = 2; version >= 1; version--) {
		BString path;
		path << "/api/v" << version << "/notifications?limit=" << kPageSize;
		if (mentions)
			path << "&types[]=mention&types[]=quote";
		if (!older.IsEmpty())
			path = with_value(path, "max_id", older);
		page = load_page(account, path, PAGE_NOTIFICATIONS, cancelled);
		// servers before 4.3 have version 1 only
		if (page.answer.code != 404)
			break;
	}
	return page;
}


Found
search(const BString& account, const char* text, int32* cancelled)
{
	Found found;
	found.answer = call_server(account, Call(with_value(
		"/api/v2/search?resolve=true&limit=20", "q", text)), cancelled);
	if (!found.answer.IsOk())
		return found;
	BMessage part;
	if (found.answer.json.FindMessage("accounts", &part) == B_OK)
		read_people(part, &found.people);
	part.MakeEmpty();
	if (found.answer.json.FindMessage("statuses", &part) == B_OK)
		read_posts(part, &found.posts);
	part.MakeEmpty();
	if (found.answer.json.FindMessage("hashtags", &part) == B_OK)
		read_names(part, &found.tags);
	found.answer.json.MakeEmpty();
	return found;
}


Thread
load_thread(const BString& account, const BString& post, int32* cancelled)
{
	Thread thread;
	thread.answer.status = B_BAD_VALUE;
	if (!is_id(post))
		return thread;
	BString path("/api/v1/statuses/");
	path << post;
	thread.answer = call_server(account, Call(path), cancelled);
	if (!thread.answer.IsOk())
		return thread;
	thread.post = read_post(thread.answer.json);
	if (thread.post == NULL) {
		thread.answer.status = B_BAD_DATA;
		return thread;
	}
	path << "/context";
	const Answer context = call_server(account, Call(path), cancelled);
	if (!context.IsOk()) {
		thread.answer = context;
		return thread;
	}
	BMessage part;
	if (context.json.FindMessage("ancestors", &part) == B_OK)
		read_posts(part, &thread.before);
	part.MakeEmpty();
	if (context.json.FindMessage("descendants", &part) == B_OK)
		read_posts(part, &thread.after);
	return thread;
}


Profile
load_profile(const BString& account, const BString& person, bool own,
	int32* cancelled)
{
	Profile profile;
	profile.answer.status = B_BAD_VALUE;
	if (!is_id(person))
		return profile;
	BString path("/api/v1/accounts/");
	path << person;
	profile.answer = call_server(account, Call(path), cancelled);
	if (!profile.answer.IsOk())
		return profile;
	profile.person = read_person(profile.answer.json);
	if (profile.person == NULL) {
		profile.answer.status = B_BAD_DATA;
		return profile;
	}
	if (!own) {
		path = "/api/v1/accounts/relationships?id[]=";
		path << person;
		const Answer answer = call_server(account, Call(path), cancelled);
		if (answer.IsOk()) {
			each_in_list(answer.json, 1, [&](const BMessage& item) {
				profile.relation = read_relation(item);
			});
		}
	}
	return profile;
}


// #pragma mark - writing


Answer
change(const BString& account, const char* method, const char* path,
	int32* cancelled, const BString& body)
{
	Call call(method, path);
	call.body = body;
	if (body.IsEmpty() && strcmp(method, "POST") == 0)
		call.body = "{}";
	return call_server(account, call, cancelled);
}


Answer
load_source(const BString& account, const BString& post, BString* text,
	BString* warning, int32* cancelled)
{
	Answer answer;
	answer.status = B_BAD_VALUE;
	if (!is_id(post))
		return answer;
	BString path("/api/v1/statuses/");
	path << post << "/source";
	answer = call_server(account, Call(path), cancelled);
	if (answer.IsOk()) {
		*text = clean_text(answer.json.GetString("text", ""), kLongestSource);
		*warning = clean_line(answer.json.GetString("spoiler_text", ""),
			kLongestSource);
	}
	return answer;
}


Answer
load_post(const BString& account, const BString& id, PostRef* post,
	int32* cancelled)
{
	Answer answer;
	answer.status = B_BAD_VALUE;
	if (!is_id(id))
		return answer;
	BString path("/api/v1/statuses/");
	path << id;
	answer = call_server(account, Call(path), cancelled);
	if (answer.IsOk()) {
		*post = read_post(answer.json);
		if (*post == NULL || (*post)->id != id)
			answer.status = B_BAD_DATA;
	}
	return answer;
}


void
fill_draft(Draft* draft, const Post& post)
{
	draft->visibility = post.visibility;
	draft->sensitive = post.sensitive;
	draft->language = post.language;
	draft->replyTo = post.replyTo;
	draft->quote = post.quote != NULL ? post.quote->id : BString();
	draft->media.clear();
	for (size_t i = 0; i < post.media.size(); i++) {
		DraftMedia media;
		media.id = post.media[i].id;
		media.path = media.id;
		media.description = post.media[i].description;
		media.sentDescription = media.description;
		media.existing = true;
		draft->media.push_back(media);
	}
}


static BString
trimmed(const BString& text)
{
	BString result(text);
	result.Trim();
	return result;
}


bool
is_worth_keeping(const Draft& draft, const BString& text,
	const BString& start)
{
	if (draft.unsure)
		return true;
	const BString written(trimmed(text));
	if (!written.IsEmpty() && written != trimmed(start))
		return true;
	for (size_t i = 0; i < draft.media.size(); i++) {
		// of a post that is only changed, they are safe at the server
		if (!draft.media[i].existing || draft.edit.IsEmpty())
			return true;
	}
	return false;
}


std::vector<DraftMedia>
move_draft(Draft* draft, const BString& account, const BString& me)
{
	std::vector<DraftMedia> again;
	std::vector<DraftMedia> stay;
	for (size_t i = 0; i < draft->media.size(); i++) {
		if (draft->media[i].existing)
			stay.push_back(draft->media[i]);
		else
			again.push_back(draft->media[i]);
	}
	draft->media = stay;
	draft->account = account;
	draft->me = me;
	draft->key.Truncate(0);
	draft->edit.Truncate(0);
	draft->unsure = false;
	return again;
}


// Looks whether the post of an earlier try is there after all: one of after
// that try, and the same in what a person would call the same post.
static status_t
find_sent(const Draft& draft, BString* id, int32* cancelled)
{
	if (!is_id(draft.me))
		return B_BAD_VALUE;
	BString path("/api/v1/accounts/");
	path << draft.me << "/statuses?limit=20&exclude_reblogs=true";
	const Page page = load_page(draft.account, path, PAGE_POSTS, cancelled);
	if (!page.answer.IsOk())
		return page.answer.status;
	// By the clock of the server, which may be another one than ours: how
	// long ago the first try was, and a little for a clock without parts of
	// seconds.
	time_t now = read_http_time(page.answer.date);
	if (now == 0)
		now = time(NULL);
	const time_t since = now - (system_time() - draft.firstTry) / 1000000 - 5;
	for (size_t i = 0; i < page.posts.size(); i++) {
		const Post& post = *page.posts[i];
		// a server may make "unlisted" of "public" for some people
		if (post.created < since || post.replyTo != draft.replyTo
			|| (post.visibility != draft.sentVisibility
				&& (draft.sentVisibility != VISIBLE_PUBLIC
					|| post.visibility != VISIBLE_UNLISTED))) {
			continue;
		}
		BString text;
		BString warning;
		const Answer answer = load_source(draft.account, post.id, &text,
			&warning, cancelled);
		if (!answer.IsOk())
			return answer.status;
		if (trimmed(text) == trimmed(draft.sentText)) {
			*id = post.id;
			return B_OK;
		}
	}
	id->Truncate(0);
	return B_OK;
}


static BString
body_of(const Draft& draft)
{
	JsonText body;
	body.Add("status", draft.text);
	body.Add("spoiler_text", draft.warning);
	body.Add("sensitive", draft.sensitive || !draft.warning.IsEmpty());
	if (!draft.language.IsEmpty())
		body.Add("language", draft.language);
	std::vector<BString> ids;
	std::vector<std::pair<BString, BString>> descriptions;
	for (size_t i = 0; i < draft.media.size(); i++) {
		ids.push_back(draft.media[i].id);
		descriptions.push_back(std::make_pair(draft.media[i].id,
			draft.media[i].description));
	}
	if (!ids.empty() || !draft.edit.IsEmpty())
		body.Add("media_ids", ids);
	if (!draft.edit.IsEmpty()) {
		if (!ids.empty())
			body.AddDescriptions("media_attributes", descriptions);
		return body.Finish();
	}
	body.Add("visibility", visibility_name(draft.visibility));
	if (!draft.replyTo.IsEmpty())
		body.Add("in_reply_to_id", draft.replyTo);
	if (!draft.quote.IsEmpty())
		body.Add("quoted_status_id", draft.quote);
	return body.Finish();
}


Published
publish(const Draft& draft, int32* cancelled)
{
	Published result;
	result.draft = draft;
	Draft& next = result.draft;

	bool changed = body_of(next) != next.sentBody;
	for (size_t i = 0; i < next.media.size(); i++)
		changed |= next.media[i].description != next.media[i].sentDescription;
	if (next.unsure && next.edit.IsEmpty() && (changed
			|| next.key.IsEmpty() || system_time() - next.firstTry > kKeyLife)) {
		// Something was changed after a try of which nobody knows whether it
		// arrived. The key is of what was sent then, and a new one could
		// place the post twice: so look first.
		BString sent;
		result.answer.status = find_sent(next, &sent, cancelled);
		if (!result.answer.IsOk())
			return result;
		next.key.Truncate(0);
		if (!sent.IsEmpty()) {
			if (next.visibility != next.sentVisibility
				|| next.quote != next.sentQuote) {
				result.alreadyThere = true;
				result.answer.status = B_NOT_ALLOWED;
				return result;
			}
			next.edit = sent;
		}
		next.unsure = false;
	}

	// Descriptions that were written after the picture went up. Those of a
	// post that is there go with its text.
	for (size_t i = 0; i < next.media.size() && next.edit.IsEmpty(); i++) {
		DraftMedia& media = next.media[i];
		if (media.description == media.sentDescription)
			continue;
		JsonText description;
		description.Add("description", media.description);
		BString path("/api/v1/media/");
		path << media.id;
		Call call("PUT", path);
		call.body = description.Finish();
		result.answer = call_server(draft.account, call, cancelled);
		if (!result.answer.IsOk())
			return result;
		media.sentDescription = media.description;
	}

	const BString body = body_of(next);
	BString path("/api/v1/statuses");
	if (!next.edit.IsEmpty())
		path << '/' << next.edit;
	Call call(next.edit.IsEmpty() ? "POST" : "PUT", path);
	call.body = body;
	if (next.edit.IsEmpty()) {
		if (next.key.IsEmpty() || body != next.sentBody)
			next.key = random_text();
		if (next.key.IsEmpty()) {
			result.answer.status = B_ERROR;
			return result;
		}
		call.key = next.key;
	}
	if (!next.unsure)
		next.firstTry = system_time();
	next.sentText = next.text;
	next.sentBody = body;
	next.sentQuote = next.quote;
	next.sentVisibility = next.visibility;
	result.answer = call_server(draft.account, call, cancelled);
	next.unsure = result.answer.MayHaveArrived();
	if (result.answer.IsOk())
		result.post = read_post(result.answer.json);
	return result;
}


Answer
upload_media(const BString& account, DraftMedia* media, int32* cancelled)
{
	Call call("POST", "/api/v2/media");
	call.timeout = kUploadTimeout;
	Answer answer;
	answer.status = add_file(&call, media->path, media->type);
	if (answer.status != B_OK) {
		// the file, not the network
		answer.code = 400;
		media->error = strerror(answer.status);
		return answer;
	}
	answer = call_server(account, call, cancelled);
	Media sent;
	if (answer.IsOk() && !read_media(answer.json, &sent))
		answer.status = B_BAD_DATA;
	// 202 and 206: the server is not ready with it
	BString path("/api/v1/media/");
	path << sent.id;
	bool ready = answer.code == 200;
	for (int32 i = 0; answer.IsOk() && !ready; i++) {
		if (i == 150 || atomic_get(cancelled) != 0) {
			answer.status = i == 150 ? B_TIMED_OUT : B_CANCELED;
			break;
		}
		snooze(i < 10 ? 500000 : 2000000);
		answer = call_server(account, Call(path), cancelled);
		ready = answer.code == 200;
	}
	if (answer.IsOk())
		media->id = sent.id;
	else {
		media->error = error_text(answer);
		if (media->error.IsEmpty())
			media->error = strerror(answer.status);
	}
	return answer;
}


// #pragma mark - new posts by themselves


EventReader::EventReader(const std::function<void(const char* event,
	const BString& id)>& event)
	:
	fEvent(event)
{
}


bool
EventReader::Read(const char* data, size_t size)
{
	while (size > 0) {
		const char* const end = static_cast<const char*>(
			memchr(data, '\n', size));
		const size_t length = end != NULL ? end - data : size;
		if (fLine.Length() + length > kLongestLine)
			return false;
		fLine.Append(data, length);
		if (end == NULL)
			return true;
		_Line();
		fLine.Truncate(0);
		data += length + 1;
		size -= length + 1;
	}
	return true;
}


void
EventReader::_Line()
{
	if (fLine.EndsWith("\r"))
		fLine.Truncate(fLine.Length() - 1);
	if (fLine.IsEmpty()) {
		if (fName == "status.update") {
			// the whole post; it is asked for again, so only the id
			BMessage post;
			const bool good = BPrivate::BJson::Parse(fData, post) == B_OK;
			fData = good ? post.GetString("id", "") : "";
		}
		if (!fName.IsEmpty())
			fEvent(fName, is_id(fData) ? fData : BString());
		fName.Truncate(0);
		fData.Truncate(0);
	} else if (fLine.StartsWith("event:")) {
		fName = clean_line(fLine.String() + 6, 40);
	} else if (fLine.StartsWith("data:")) {
		// only an id is used from here; the rest is asked for
		if (fName == "status.update")
			fData = fLine.String() + 5;
		else
			fData = clean_line(fLine.String() + 5, 65);
	}
}


void
listen(const BString& account,
	const std::function<void(const char* event, const BString& id)>& event,
	int32* cancelled)
{
	bigtime_t pause = 5000000;
	while (atomic_get(cancelled) == 0) {
		EventReader reader(event);
		bool opened = false;
		Call call("/api/v1/streaming/user");
		call.timeout = kSilence;
		call.stream = [&](const char* data, size_t size) {
			if (!opened) {
				opened = true;
				event("open", "");
			}
			return reader.Read(data, size);
		};
		const bigtime_t start = system_time();
		const Answer answer = call_server(account, call, cancelled);
		event("close", "");
		// The server says no, or sends us to another one, where the token
		// must not go: then the window asks now and then.
		if (answer.code != 0 && answer.code != 200 && answer.code != 429
			&& answer.code < 500) {
			return;
		}
		if (system_time() - start > 60000000)
			pause = 5000000;
		for (bigtime_t end = system_time() + pause; system_time() < end
				&& atomic_get(cancelled) == 0;) {
			snooze(200000);
		}
		if (pause < 300000000)
			pause *= 2;
	}
}
