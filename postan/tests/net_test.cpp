/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Host test: calls to a server that is good, broken or hostile, with the
 * real BHttpRequest and BJson, against fake_server.py.
 */


#include "HostParts.h"

#include <UnicodeChar.h>

#include <OnlineAccounts.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

#include "Checks.h"
#include "Client.h"


static int sFailed = 0;

#define CHECK(what) \
	do { \
		if (!(what)) { \
			printf("%s:%d: %s\n", __FILE__, __LINE__, #what); \
			sFailed++; \
		} \
	} while (false)


// In place of libr5online: the account "good" is at good.example.
status_t
r5_online_get_server_token(const char* account, const char* service,
	BString* address, BString* token)
{
	if (strcmp(account, "gone") == 0)
		return B_NOT_ALLOWED;
	*address = "https://";
	*address << account << ".example";
	*token = "token-";
	*token << account << ".example";
	return B_OK;
}


// The real one needs ICU. It is only asked for characters that are whole.
uint32
BUnicodeChar::FromUTF8(const char** in)
{
	const uint8* bytes = reinterpret_cast<const uint8*>(*in);
	const int more = bytes[0] < 0x80 ? 0 : bytes[0] < 0xe0 ? 1
		: bytes[0] < 0xf0 ? 2 : 3;
	uint32 code = more == 0 ? bytes[0] : bytes[0] & (0x3f >> more);
	for (int i = 1; i <= more; i++)
		code = code << 6 | (bytes[i] & 0x3f);
	*in += more + 1;
	return code;
}


static std::string
log_text()
{
	std::ifstream file(getenv("NET_HOST_LOG"));
	std::stringstream text;
	text << file.rdbuf();
	return text.str();
}


static size_t
count_of(const std::string& text, const std::string& part)
{
	size_t count = 0;
	for (size_t at = 0; (at = text.find(part, at)) != std::string::npos;
			at += part.size()) {
		count++;
	}
	return count;
}


static const char* const kHome = "/api/v1/timelines/home?limit=40";
static int32 sNever = 0;


static void
test_pages()
{
	Page page = load_page("good", kHome, PAGE_POSTS, &sNever);
	CHECK(page.answer.IsOk() && page.posts.size() == 40);
	CHECK(page.posts.size() == 40 && page.posts[0]->id == "130");
	CHECK(page.answer.older == "91" && page.answer.newer == "130");
	page = load_newer("good", kHome, PAGE_POSTS, "20", &sNever);
	CHECK(page.answer.IsOk() && page.posts.size() == 110);
	bool ordered = true;
	for (size_t i = 0; i < page.posts.size(); i++)
		ordered &= atoi(page.posts[i]->id) == 130 - (int)i;
	CHECK(ordered);
	page = load_newer("good", kHome, PAGE_POSTS, "130", &sNever);
	CHECK(page.answer.IsOk() && page.posts.empty());

	page = load_notifications("good", false, "", &sNever);
	CHECK(page.notifications.size() == 1 && page.notifications[0].post);
	page = load_notifications("old", false, "", &sNever);
	CHECK(page.answer.IsOk() && page.notifications.size() == 1);
	CHECK(page.notifications.size() == 1
		&& page.notifications[0].kind == NOTIFY_FOLLOW);
}


static void
test_broken()
{
	Page page = load_page("gone", kHome, PAGE_POSTS, &sNever);
	CHECK(page.answer.status == B_NOT_ALLOWED
		&& !page.answer.MayHaveArrived());
	CHECK(!load_page("nowhere", kHome, PAGE_POSTS, &sNever).answer.IsOk());
	CHECK(!load_page("badcert", kHome, PAGE_POSTS, &sNever).answer.IsOk());
	CHECK(!load_page("html", kHome, PAGE_POSTS, &sNever).answer.IsOk());
	CHECK(!load_page("cut", kHome, PAGE_POSTS, &sNever).answer.IsOk());
	CHECK(!load_page("deep", kHome, PAGE_POSTS, &sNever).answer.IsOk());
	bigtime_t start = system_time();
	CHECK(!load_page("big", kHome, PAGE_POSTS, &sNever).answer.IsOk());
	CHECK(system_time() - start < 5000000);

	page = load_page("busy", kHome, PAGE_POSTS, &sNever);
	CHECK(page.answer.status == B_BUSY);
	CHECK(page.answer.error == "Too many requests");
	page = load_page("hostile", kHome, PAGE_POSTS, &sNever);
	CHECK(page.answer.IsOk() && page.posts.size() == 1);
	CHECK(page.answer.older.IsEmpty() && page.answer.newer.IsEmpty());

	// the token does not follow a redirect
	page = load_page("redirect", kHome, PAGE_POSTS, &sNever);
	CHECK(!page.answer.IsOk() && page.answer.code == 307);
	CHECK(log_text().find("thief.example") == std::string::npos);

	// a person who closes the window does not wait
	int32 cancelled = 0;
	start = system_time();
	std::thread stop([&] {
		snooze(500000);
		atomic_set(&cancelled, 1);
	});
	page = load_page("silent", kHome, PAGE_POSTS, &cancelled);
	stop.join();
	CHECK(page.answer.status == B_CANCELED);
	CHECK(system_time() - start < 3000000);
}


static Draft
draft_for(const char* account, const char* text)
{
	Draft draft;
	draft.account = account;
	draft.me = "1";
	draft.text = text;
	return draft;
}


static size_t
placed(const char* account)
{
	BString path("/api/v1/accounts/1/statuses");
	return load_page(account, path, PAGE_POSTS, &sNever).posts.size();
}


static void
test_drafts()
{
	Post post;
	post.visibility = VISIBLE_FOLLOWERS;
	Media picture;
	picture.id = "5";
	picture.description = "A loaf";
	Draft draft;

	// written again: the post is gone, so its text is all there is
	fill_draft(&draft, post);
	CHECK(draft.visibility == VISIBLE_FOLLOWERS && draft.media.empty());
	CHECK(is_worth_keeping(draft, "Hello", ""));
	CHECK(!is_worth_keeping(draft, " \n", ""));
	post.media.push_back(picture);
	fill_draft(&draft, post);
	CHECK(is_worth_keeping(draft, "", ""));
	// only changed: it is safe at the server
	draft.edit = "9";
	CHECK(!is_worth_keeping(draft, "Hello", "Hello "));
	CHECK(is_worth_keeping(draft, "Hello!", "Hello"));
	draft.unsure = true;
	CHECK(is_worth_keeping(draft, "Hello", "Hello"));

	// another account: files go up again there, with their descriptions
	Draft moved;
	moved.account = "a";
	moved.key = "key";
	moved.unsure = true;
	DraftMedia file;
	file.id = "77";
	file.path = "/loaf.png";
	file.description = "A loaf";
	moved.media.push_back(file);
	const std::vector<DraftMedia> files = move_draft(&moved, "b", "2");
	CHECK(moved.account == "b" && moved.me == "2" && moved.media.empty());
	CHECK(moved.key.IsEmpty() && !moved.unsure);
	CHECK(files.size() == 1 && files[0].path == "/loaf.png"
		&& files[0].description == "A loaf");
}


static void
test_publish()
{
	const char* const kText = "First \"loaf\" \\ \n\xc3\xa9 \xf0\x9f\x8d\x9e";
	Published result = publish(draft_for("good", kText), &sNever);
	CHECK(result.answer.IsOk() && result.post != NULL);
	CHECK(placed("good") == 1);

	// the answer got lost, and the person tries again
	result = publish(draft_for("drop1", "Hello"), &sNever);
	CHECK(!result.answer.IsOk() && result.draft.unsure);
	CHECK(result.draft.text == "Hello");
	result = publish(result.draft, &sNever);
	CHECK(result.answer.IsOk() && placed("drop1") == 1);

	// the same, and the text was changed in between
	result = publish(draft_for("drop2", "Helo"), &sNever);
	CHECK(!result.answer.IsOk() && result.draft.unsure);
	result.draft.text = "Hello";
	result = publish(result.draft, &sNever);
	CHECK(result.answer.IsOk() && placed("drop2") == 1);
	BString text;
	BString warning;
	CHECK(load_source("drop2", "1002", &text, &warning, &sNever).IsOk());
	CHECK(text == "Hello");

	// who sees it was changed after a try that arrived: nothing in silence
	Draft shown = draft_for("drop3", "Hello ");
	shown.quote = "7";
	result = publish(shown, &sNever);
	CHECK(!result.answer.IsOk() && result.draft.unsure);
	result.draft.visibility = VISIBLE_FOLLOWERS;
	result = publish(result.draft, &sNever);
	CHECK(!result.answer.IsOk() && result.alreadyThere);
	CHECK(result.draft.sentVisibility == VISIBLE_PUBLIC);
	CHECK(placed("drop3") == 1);
	// what it quotes neither
	Draft other(result.draft);
	other.visibility = VISIBLE_PUBLIC;
	other.quote = "8";
	CHECK(publish(other, &sNever).alreadyThere && placed("drop3") == 1);
	// back to what it was: it is that post, and not a second one
	other.quote = "7";
	CHECK(publish(other, &sNever).answer.IsOk() && placed("drop3") == 1);
	// the person took the old one away: now it is placed
	const Page there = load_page("drop3", "/api/v1/accounts/1/statuses",
		PAGE_POSTS, &sNever);
	CHECK(there.posts.size() == 1);
	CHECK(change("drop3", "DELETE", BString("/api/v1/statuses/")
		<< there.posts[0]->id, &sNever).IsOk());
	result = publish(result.draft, &sNever);
	CHECK(result.answer.IsOk() && !result.alreadyThere
		&& result.post->visibility == VISIBLE_FOLLOWERS);
	CHECK(placed("drop3") == 1);

	// an older post with the same text is another post, and stays
	result = publish(draft_for("dropold", "Good morning"), &sNever);
	CHECK(!result.answer.IsOk() && result.draft.unsure);
	result.draft.text = "Good morning!";
	result = publish(result.draft, &sNever);
	CHECK(result.answer.IsOk() && placed("dropold") == 2);
	CHECK(load_source("dropold", "900", &text, &warning, &sNever).IsOk());
	CHECK(text == "Good morning");

	// the post as it is now
	PostRef now;
	CHECK(load_post("dropold", "900", &now, &sNever).IsOk()
		&& now->id == "900");
	CHECK(!load_post("dropold", "901", &now, &sNever).IsOk());
	CHECK(!load_post("dropold", "../x", &now, &sNever).IsOk());

	// it never arrived: then it is placed, once
	Draft draft = draft_for("good", "New text");
	draft.unsure = true;
	draft.key = "old key";
	draft.sentText = "Old text";
	draft.sentBody = "{}";
	result = publish(draft, &sNever);
	CHECK(result.answer.IsOk() && placed("good") == 2);

	// refused: the text is still there
	result = publish(draft_for("gone", "Hello"), &sNever);
	CHECK(!result.answer.IsOk() && !result.draft.unsure
		&& result.draft.text == "Hello");

	DraftMedia media;
	media.path = getenv("NET_HOST_LOG");
	media.type = "image/png";
	CHECK(upload_media("good", &media, &sNever).IsOk() && media.id == "77");
	media.path = "/nothing/here";
	media.id = "";
	CHECK(!upload_media("good", &media, &sNever).IsOk());
	CHECK(!media.error.IsEmpty() && media.id.IsEmpty());
}


static status_t
picture(const char* address, size_t* size = NULL)
{
	BMallocIO data;
	const status_t status = load_picture_data(address, "https://good.example",
		&sNever, &data);
	uint32 width = 0;
	uint32 height = 0;
	if (status == B_OK) {
		CHECK(read_picture_size(static_cast<const uint8*>(data.Buffer()),
			data.BufferLength(), &width, &height));
		CHECK(width == 60 && height == 40);
	}
	return status;
}


static void
test_pictures()
{
	CHECK(picture("https://files.example/good.png") == B_OK);
	CHECK(picture("https://files.example/moved") == B_OK);
	CHECK(picture("https://files.example/relative") == B_OK);
	CHECK(picture("https://files.example/none") == B_ENTRY_NOT_FOUND);
	CHECK(picture("https://files.example/round") == B_NOT_ALLOWED);
	CHECK(picture("https://files.example/plain") == B_NOT_ALLOWED);
	CHECK(picture("https://files.example/inside") == B_NOT_ALLOWED);
	CHECK(picture("https://files.example/file") == B_NOT_ALLOWED);
	CHECK(picture("https://files.example/endless") != B_OK);
	// no token for anybody but the server itself
	std::istringstream lines(log_text());
	for (std::string line; std::getline(lines, line);) {
		if (line.find("\"files.example\"") != std::string::npos)
			CHECK(line.find("token-") == std::string::npos);
	}

	uint32 width;
	uint32 height;
	const uint8 kJpeg[] = { 0xff, 0xd8, 0xff, 0xe0, 0, 4, 1, 2, 0xff, 0xc2, 0,
		11, 8, 0, 40, 0, 60, 1, 1 };
	for (size_t i = 0; i < sizeof(kJpeg); i++) {
		const std::vector<uint8> cut(kJpeg, kJpeg + i);
		if (read_picture_size(cut.data(), i, &width, &height))
			CHECK(width == 60 && height == 40);
	}
	CHECK(read_picture_size(kJpeg, sizeof(kJpeg), &width, &height));
	const uint8 kLoop[] = { 0xff, 0xd8, 0xff, 0xe0, 0, 0, 0xff, 0xe0, 0, 0,
		0xff, 0xe0, 0, 0, 0, 0, 0, 0 };
	CHECK(!read_picture_size(kLoop, sizeof(kLoop), &width, &height));
	CHECK(!read_picture_size((const uint8*)"<svg", 4, &width, &height));
}


static void
test_events()
{
	int32 cancelled = 0;
	std::string events;
	std::thread stop([&] {
		snooze(2000000);
		atomic_set(&cancelled, 1);
	});
	listen("good", [&](const char* event, const BString& id) {
		events += std::string(event) + ":" + id.String() + " ";
	}, &cancelled);
	stop.join();
	CHECK(events == "open: update: delete:109 delete: "
		"status.update:8 status.update: close: ");
	// another server has it: the token stays, and it ends by itself
	listen("redirect", [](const char*, const BString&) {}, &sNever);
	CHECK(log_text().find("thief.example") == std::string::npos);
}


static void
test_count()
{
	CHECK(count_characters("Hi \xc3\xa9", 23) == 4);
	CHECK(count_characters("https://a.example/very/long/address/of/a/page x",
		23) == 25);
	CHECK(count_characters("@mara@meadow.example hi", 23) == 8);
	CHECK(count_characters("a@b.example", 23) == 11);
	CHECK(find_parts("#a #1 ##b @x. (https://a.example/b)").size() == 4);
	CHECK(find_parts("https:// # @ @@ http://x").empty());
	CHECK(count_characters("", 23) == 0);
}


// The server to look at Postan with gives what Postan can read.
static void
test_demo()
{
	Account account;
	account.id = "demo";
	CHECK(load_account(&account, &sNever).IsOk());
	CHECK(account.me != NULL && account.me->id == "1");
	CHECK(account.limits.version == 7 && account.limits.translates);
	CHECK(account.feeds.size() == 1 && account.tags.size() == 1);
	CHECK(account.readUpTo == "2");
	const Page home = load_page("demo", kHome, PAGE_POSTS, &sNever);
	CHECK(home.posts.size() == 40 && !home.answer.older.IsEmpty());
	bool boost = false;
	bool quote = false;
	bool poll = false;
	bool media = false;
	PostRef thread;
	for (size_t i = 0; i < home.posts.size(); i++) {
		const PostRef& post = home.posts[i];
		boost |= post->booster != NULL;
		quote |= post->quote != NULL;
		poll |= post->poll != NULL;
		if (post->media.size() == 4 && post->booster == NULL) {
			media = true;
			thread = post;
		}
		for (size_t j = 0; j < post->text.links.size(); j++)
			CHECK(is_web_address(post->text.links[j].address));
	}
	CHECK(boost && quote && poll && media);
	if (thread != NULL) {
		const ::Thread loaded = load_thread("demo", thread->id, &sNever);
		CHECK(loaded.before.empty() && loaded.after.size() == 3);
	}
	Page page = load_notifications("demo", false, "", &sNever);
	CHECK(page.notifications.size() == 5);
	page = load_page("demo", "/api/v1/conversations?limit=40",
		PAGE_CONVERSATIONS, &sNever);
	CHECK(page.conversations.size() == 1);
	page = load_page("demo", "/api/v2/suggestions?limit=5", PAGE_PEOPLE,
		&sNever);
	CHECK(page.people.size() == 2);
	page = load_page("demo", "/api/v1/trends/tags?limit=5", PAGE_TAGS,
		&sNever);
	CHECK(page.tags.size() == 2);
	const Profile profile = load_profile("demo", "2", false, &sNever);
	CHECK(profile.answer.IsOk() && profile.relation.following);
	const Found found = search("demo", "bread", &sNever);
	CHECK(found.answer.IsOk() && found.tags.size() == 1
		&& !found.posts.empty());
	if (thread == NULL)
		return;
	BString path("/api/v1/statuses/");
	path << thread->id << "/favourite";
	const Answer answer = change("demo", "POST", path, &sNever);
	const PostRef liked = read_post(answer.json);
	CHECK(liked != NULL && liked->liked && liked->likes == 13);
	Draft draft;
	draft.account = "demo";
	draft.text = "One < two";
	draft.replyTo = thread->id;
	const Published published = publish(draft, &sNever);
	CHECK(published.answer.IsOk() && published.post != NULL
		&& published.post->replyTo == thread->id
		&& published.post->text.text == "One < two");
}


int
main(int argc, char** argv)
{
	gServerPort = atoi(argv[1]);
	if (argc > 2 && strcmp(argv[2], "demo") == 0) {
		test_demo();
		printf(sFailed == 0 ? "demo: ok\n" : "demo: %d failed\n", sFailed);
		return sFailed == 0 ? 0 : 1;
	}
	test_count();
	test_pages();
	test_broken();
	test_drafts();
	test_publish();
	test_pictures();
	test_events();
	printf(sFailed == 0 ? "net: ok\n" : "net: %d failed\n", sFailed);
	return sFailed == 0 ? 0 : 1;
}
