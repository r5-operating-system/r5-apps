/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Host test: what a server sends, good, broken and hostile.
 */


#include <Json.h>
#include <Message.h>

#include <stdio.h>

#include <string>

#include "Checks.h"
#include "Model.h"
#include "PostText.h"


using BPrivate::BJson;

static int sFailed = 0;

#define CHECK(what) \
	do { \
		if (!(what)) { \
			printf("%s:%d: %s\n", __FILE__, __LINE__, #what); \
			sFailed++; \
		} \
	} while (false)


static BMessage
parse(const std::string& json)
{
	BMessage message;
	if (BJson::Parse(json.c_str(), message) != B_OK) {
		printf("not JSON: %.80s\n", json.c_str());
		sFailed++;
	}
	return message;
}


static PostText
text_of(const std::string& html, bool hideQuote = false)
{
	PostText text;
	text.SetTo(html.c_str(), hideQuote);
	return text;
}


static void
test_checks()
{
	CHECK(is_id("109") && is_id("01HX-a_b"));
	CHECK(!is_id("") && !is_id(NULL) && !is_id("../x") && !is_id("1?a=b"));
	CHECK(!is_id("1%2f") && !is_id("\xc3\xa9"));
	CHECK(is_id(std::string(64, '1').c_str()));
	CHECK(!is_id(std::string(65, '1').c_str()));
	CHECK(compare_ids("9", "10") < 0 && compare_ids("11", "10") > 0);
	CHECK(compare_ids("10", "10") == 0);

	CHECK(clean_line("a\nb\x01\x7f", 100) == "a b");
	CHECK(clean_line("a\xe2\x80\xae" "b", 100) == "ab");
	CHECK(clean_line("a\xff\xc3", 100) == "a");
	CHECK(clean_line("a\xc3\xa9", 2) == "a");
	CHECK(clean_text("a\nb", 100) == "a\nb");
	CHECK(clean_line("\xed\xa0\x80\xc0\xaf", 100) == "");

	CHECK(is_web_address("https://meadow.example/@mara?a=1#b"));
	CHECK(is_web_address("http://meadow.example:3000/"));
	CHECK(!is_web_address("javascript:alert(1)") && !is_web_address("file:///x"));
	CHECK(!is_web_address("https://good.example@thief.example/"));
	CHECK(!is_web_address("https://a.example\\@b.example/"));
	CHECK(!is_web_address("https://a.example/x y") && !is_web_address("https:///"));
	CHECK(!is_web_address("https://a.example:80a/") && !is_web_address(NULL));
	CHECK(!is_web_address(("https://a.example/" + std::string(3000, 'a')).c_str()));

	CHECK(is_picture_address("https://files.example/a.png", NULL));
	CHECK(!is_picture_address("http://files.example/a.png", NULL));
	CHECK(!is_picture_address("https://192.168.1.1/a.png", NULL));
	CHECK(!is_picture_address("https://[::1]/a.png", NULL));
	CHECK(!is_picture_address("https://localhost/a.png", NULL));
	CHECK(!is_picture_address("https://printer.local/a.png", NULL));
	CHECK(is_picture_address("http://127.0.0.1:80/a", "http://127.0.0.1:80"));
	CHECK(!is_picture_address("http://127.0.0.1:801/a", "http://127.0.0.1:80"));
	CHECK(!is_picture_address("http://127.0.0.1:80/a", "https://a.example"));
	CHECK(encode_address_part("a b&c/\xc3\xa9") == "a%20b%26c%2F%C3%A9");
}


static void
test_text()
{
	PostText text = text_of("<p>Hello <a href=\"https://a.example/@b\" "
		"class=\"u-url mention\">@<span>b</span></a>!</p><p>Two<br>lines</p>");
	CHECK(text.text == "Hello @b!\n\nTwo\nlines");
	CHECK(text.links.size() == 1 && text.links[0].kind == LINK_PERSON);
	CHECK(text.links[0].start == 6 && text.links[0].end == 8);

	text = text_of("<a href=\"https://a.example/very/long\"><span "
		"class=\"invisible\">https://</span><span class=\"ellipsis\">a.example/"
		"very</span><span class=\"invisible\">/long</span></a>");
	CHECK(text.text == "a.example/very\xe2\x80\xa6");
	CHECK(text.links.size() == 1 && text.links[0].kind == LINK_WEB);

	CHECK(text_of("a<script>alert('<p>x</p>')</script>b").text == "ab");
	CHECK(text_of("a<style>p{}</style>b<script>never closed").text == "ab");
	CHECK(text_of("a<img src=x onerror=alert(1)>b<b>c</b>").text == "abc");
	CHECK(text_of("a<!-- <p>x</p> -->b<!-- open").text == "ab");
	CHECK(text_of("1 < 2 &amp; 3 &gt; 2 &#x41;&#66;").text
		== "1 < 2 & 3 > 2 AB");
	CHECK(text_of("a&#0;&#x202e;&#xd800;&#9999999;b&nope;").text
		== "ab&nope;");
	CHECK(text_of("<ul><li>a</li><li>b</li></ul>").text
		== "\xe2\x80\xa2 a\n\xe2\x80\xa2 b");
	CHECK(text_of("<p>a</p><p></p><br><br><br><p>b</p>").text == "a\n\nb");

	text = text_of("<a href=\"javascript:alert(1)\">x</a><a href=\"https://"
		"a.example/?a=1&amp;b=2\">y</a>");
	CHECK(text.text == "xy" && text.links.size() == 1);
	CHECK(text.links[0].address == "https://a.example/?a=1&b=2");
	// a mark that does not fit the text says nothing
	text = text_of("<a href=\"https://a.example/\" class=\"mention\">bank</a>");
	CHECK(text.links.size() == 1 && text.links[0].kind == LINK_WEB);

	CHECK(text_of("<p class=\"quote-inline\">RE: x</p><p>a</p>", true).text
		== "a");
	CHECK(text_of("<p class=\"quote-inline\">RE: x</p><p>a</p>").text
		== "RE: x\n\na");

	// deep, long, and cut off in every place
	std::string deep;
	for (int i = 0; i < 20000; i++)
		deep += "<span>";
	deep += "x";
	for (int i = 0; i < 20000; i++)
		deep += "</span>";
	CHECK(text_of(deep).text == "x");
	CHECK(text_of(std::string(1000000, 'a')).text.Length() == 64 * 1024);
	std::string many;
	for (int i = 0; i < 3000; i++)
		many += "<a href=\"https://a.example\">b</a> ";
	CHECK(text_of(many).links.size() == 500);
	const std::string whole = "<p>a&amp;<a href='https://a.example/' "
		"class=\"hashtag\">#\xc3\xa9</a><!-- x --><span class=ellipsis>b</span>";
	for (size_t i = 0; i <= whole.size(); i++) {
		text = text_of(whole.substr(0, i));
		for (size_t j = 0; j < text.links.size(); j++) {
			CHECK(text.links[j].start < text.links[j].end
				&& text.links[j].end <= text.text.Length());
		}
	}
	PostText none;
	none.SetTo(NULL);
	CHECK(none.text.IsEmpty());
}


static const std::string kPerson = "{\"id\":\"7\",\"username\":\"mara\","
	"\"acct\":\"mara\",\"display_name\":\"\",\"url\":"
	"\"https://meadow.example/@mara\",\"avatar\":\"javascript:x\"}";


static std::string
post(const char* id, const std::string& more = "")
{
	return std::string("{\"id\":\"") + id + "\",\"account\":" + kPerson
		+ ",\"content\":\"<p>Hi</p>\",\"visibility\":\"public\","
		"\"created_at\":\"2026-12-29T09:30:00.000Z\"" + more + "}";
}


static void
test_posts()
{
	CHECK(read_time("1970-01-02T00:00:01Z") == 86401);
	CHECK(read_time("2026-12-29T09:30:00.000Z") == 1798536600);
	CHECK(read_time("2026-13-01") == 0 && read_time("x") == 0
		&& read_time(NULL) == 0);

	PostRef one = read_post(parse(post("12")));
	CHECK(one != NULL && one->author->name == "mara");
	CHECK(one->author->address == "mara@meadow.example");
	CHECK(one->author->picture.IsEmpty() && one->text.text == "Hi");
	CHECK(one->visibility == VISIBLE_PUBLIC && one->timelineId == "12");

	CHECK(read_post(parse("{}")) == NULL);
	CHECK(read_post(parse("{\"id\":\"1\"}")) == NULL);
	CHECK(read_post(parse("{\"id\":1,\"account\":[]}")) == NULL);
	CHECK(read_post(parse(post("../../x"))) == NULL);

	one = read_post(parse(post("20", ",\"reblog\":" + post("12",
		",\"reblog\":" + post("3")))));
	CHECK(one != NULL && one->id == "12" && one->timelineId == "20");
	CHECK(one != NULL && one->booster != NULL);

	one = read_post(parse(post("21", ",\"quote\":{\"state\":\"accepted\","
		"\"quoted_status\":" + post("12", ",\"quote\":{\"state\":\"accepted\","
		"\"quoted_status\":" + post("3") + "}") + "}")));
	CHECK(one != NULL && one->quote != NULL && one->quote->quote == NULL);
	one = read_post(parse(post("21", ",\"quote\":{\"state\":\"deleted\","
		"\"quoted_status\":null}")));
	CHECK(one != NULL && one->quote == NULL && one->quoteGone);

	// numbers and kinds that are not what they should be
	one = read_post(parse(post("22", ",\"visibility\":\"everyone\","
		"\"replies_count\":-5,\"reblogs_count\":1e300,\"favourites_count\":"
		"\"many\",\"poll\":{\"id\":\"1\",\"options\":[]},"
		"\"media_attachments\":{\"a\":1},\"mentions\":7,\"tags\":null")));
	CHECK(one != NULL && one->replies == 0 && one->likes == 0);
	CHECK(one != NULL && one->boosts == 1000000000000LL);
	CHECK(one != NULL && one->poll == NULL && one->media.empty());

	std::string media;
	for (int i = 0; i < 100; i++) {
		media += std::string(i > 0 ? "," : "") + "{\"id\":\"5\",\"type\":"
			"\"image\",\"url\":\"https://files.example/a.png\",\"meta\":"
			"{\"small\":{\"width\":100000,\"height\":1}}}";
	}
	one = read_post(parse(post("23", ",\"media_attachments\":[" + media
		+ "]")));
	CHECK(one != NULL && one->media.size() == 16 && one->media[0].aspect == 4);
	CHECK(one != NULL && one->media[0].preview == one->media[0].address);

	const std::shared_ptr<Poll> poll = read_poll(parse("{\"id\":\"1\","
		"\"options\":[{\"title\":\"a\",\"votes_count\":3},{\"title\":\"b\","
		"\"votes_count\":null}],\"own_votes\":[1,99],\"voted\":true}"));
	CHECK(poll != NULL && poll->options.size() == 2 && poll->voted);
	CHECK(poll != NULL && poll->options[1].own && !poll->options[0].own);
	CHECK(poll != NULL && poll->options[1].votes == -1);

	Conversation talk;
	CHECK(read_conversation(parse("{\"id\":\"4\",\"unread\":true,"
		"\"accounts\":[" + kPerson + "],\"last_status\":" + post("9") + "}"),
		&talk) && talk.unread && talk.people.size() == 1);
	CHECK(!read_conversation(parse("{\"id\":\"4\",\"last_status\":null}"),
		&talk));
}


static void
test_notifications()
{
	std::vector<Notification> list;
	read_notifications(parse("{\"accounts\":[" + kPerson + "],\"statuses\":["
		+ post("12") + "],\"notification_groups\":["
		"{\"group_key\":\"favourite-12\",\"type\":\"favourite\","
		"\"notifications_count\":3,\"most_recent_notification_id\":\"77\","
		"\"sample_account_ids\":[\"7\",\"8\"],\"status_id\":\"12\"},"
		"{\"group_key\":\"x\",\"type\":\"mention\",\"page_max_id\":\"76\","
		"\"sample_account_ids\":[\"7\"],\"status_id\":\"404\"},"
		"{\"group_key\":\"y\",\"type\":\"admin.sign_up\",\"page_max_id\":"
		"\"75\",\"sample_account_ids\":[\"7\"]},"
		"{\"type\":\"follow\",\"most_recent_notification_id\":74,"
		"\"sample_account_ids\":[\"7\"]}]}"), &list);
	CHECK(list.size() == 2);
	CHECK(list.size() == 2 && list[0].kind == NOTIFY_LIKE && list[0].count == 3
		&& list[0].newest == "77" && list[0].people.size() == 1);
	CHECK(list.size() == 2 && list[1].kind == NOTIFY_FOLLOW
		&& list[1].newest == "74");

	list.clear();
	read_notifications(parse("[{\"id\":\"5\",\"type\":\"reblog\",\"account\":"
		+ kPerson + ",\"status\":" + post("12") + "},{\"id\":\"4\",\"type\":"
		"\"mention\",\"account\":" + kPerson + ",\"status\":null},7]"), &list);
	CHECK(list.size() == 1 && list[0].kind == NOTIFY_BOOST);
}


static void
test_server()
{
	Server server;
	server.Read(parse("{\"configuration\":{\"statuses\":{\"max_characters\":"
		"5000,\"max_media_attachments\":999},\"media_attachments\":"
		"{\"description_limit\":-1,\"supported_mime_types\":[\"image/png\"]},"
		"\"translation\":{\"enabled\":true}},\"api_versions\":"
		"{\"mastodon\":7}}"));
	CHECK(server.longestPost == 5000 && server.mostMedia == 16);
	CHECK(server.longestDescription == 1 && server.types.size() == 1);
	CHECK(server.translates && server.version == 7);
	Server empty;
	empty.Read(parse("[]"));
	CHECK(empty.longestPost == 500 && empty.version == 0);
}


static void
test_repairs()
{
	const std::string author = "\"account\":{\"id\":\"1\"}";
	// a post that quotes itself, in both ways a server writes it
	PostRef post = read_post(parse("{\"id\":\"7\"," + author
		+ ",\"quote\":{\"id\":\"7\"," + author + "}}"));
	CHECK(post != NULL && post->quote == NULL && post->quoteGone);
	post = read_post(parse("{\"id\":\"7\"," + author
		+ ",\"quote\":{\"state\":\"accepted\",\"quoted_status\":"
		"{\"id\":\"7\"," + author + "}}}"));
	CHECK(post != NULL && post->quote == NULL && post->quoteGone);
	// two that quote each other end after one
	post = read_post(parse("{\"id\":\"7\"," + author
		+ ",\"quote\":{\"id\":\"8\"," + author
		+ ",\"quote\":{\"id\":\"7\"," + author + "}}}"));
	CHECK(post != NULL && post->quote != NULL && post->quote->quote == NULL);

	std::vector<int> list(900);
	CHECK(cut_list(&list, 800) && list.size() == 800);
	CHECK(!cut_list(&list, 800) && list.size() == 800);

	CHECK(read_http_time("Tue, 29 Dec 2026 09:30:00 GMT")
		== read_time("2026-12-29T09:30:00Z"));
	CHECK(read_http_time("") == 0 && read_http_time(NULL) == 0);
	CHECK(read_http_time("Tue, 29 anF 2026 09:30:00 GMT") == 0);
}


int
main()
{
	test_checks();
	test_repairs();
	test_text();
	test_posts();
	test_notifications();
	test_server();
	printf(sFailed == 0 ? "model: ok\n" : "model: %d failed\n", sFailed);
	return sFailed == 0 ? 0 : 1;
}
