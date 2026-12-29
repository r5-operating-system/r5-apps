/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Reads what a server tells. BJson has refused what is nested too deep; a
 * post is followed to the one it boosts and to the one it quotes, no further.
 */


#include "Model.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>

#include "Checks.h"


static const size_t kLongestName = 300;
static const size_t kLongestAddress = 320;
static const size_t kLongestWarning = 5000;
static const size_t kLongestDescription = 20000;
static const int32 kMostMedia = 16;
static const int32 kMostOptions = 20;
static const int32 kMostFields = 20;
static const int32 kMostMentions = 200;
static const int32 kMostPeople = 20;
static const int32 kMostInList = 200;


static BString
get_id(const BMessage& json, const char* name)
{
	const char* const id = json.GetString(name, "");
	return is_id(id) ? id : "";
}


static BString
get_line(const BMessage& json, const char* name, size_t limit)
{
	return clean_line(json.GetString(name, ""), limit);
}


static BString
get_web(const BMessage& json, const char* name)
{
	const char* const address = json.GetString(name, "");
	return is_web_address(address) ? address : "";
}


// JSON has one kind of number. Neither a fraction, nor "infinite", nor what
// does not fit in the range becomes a number here.
static int64
get_count(const BMessage& json, const char* name, int64 lowest, int64 highest,
	int64 fallback)
{
	double value;
	if (json.FindDouble(name, &value) != B_OK || !isfinite(value))
		return fallback;
	return value < lowest ? lowest : value > highest ? highest : (int64)value;
}


static const int64 kHighestCount = 1000000000000LL;


static int64
get_count(const BMessage& json, const char* name)
{
	return get_count(json, name, 0, kHighestCount, 0);
}


void
each_in_list(const BMessage& list, int32 most,
	const std::function<void(const BMessage&)>& read)
{
	for (int32 i = 0; i < most; i++) {
		char name[12];
		snprintf(name, sizeof(name), "%" B_PRId32, i);
		type_code type;
		if (list.GetInfo(name, &type) != B_OK)
			break;
		BMessage item;
		if (type == B_MESSAGE_TYPE && list.FindMessage(name, &item) == B_OK)
			read(item);
	}
}


static void
each_in(const BMessage& json, const char* name, int32 most,
	const std::function<void(const BMessage&)>& read)
{
	BMessage list;
	if (json.FindMessage(name, &list) == B_OK)
		each_in_list(list, most, read);
}


time_t
read_time(const char* text)
{
	int year, month, day, hour = 0, minute = 0, second = 0;
	if (text == NULL || sscanf(text, "%4d-%2d-%2dT%2d:%2d:%2d", &year, &month,
			&day, &hour, &minute, &second) < 3
		|| year < 1970 || year > 9999 || month < 1 || month > 12 || day < 1
		|| day > 31 || hour < 0 || hour > 23 || minute < 0 || minute > 59
		|| second < 0 || second > 60) {
		return 0;
	}
	// the days since 1970, with March as the first month
	const int y = year - (month <= 2);
	const int era = y / 400;
	const int yearOfEra = y - era * 400;
	const int dayOfYear = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5
		+ day - 1;
	const int64 days = (int64)era * 146097 + yearOfEra * 365 + yearOfEra / 4
		- yearOfEra / 100 + dayOfYear - 719468;
	return days * 86400 + hour * 3600 + minute * 60 + second;
}


time_t
read_http_time(const char* text)
{
	static const char* const kMonths = "JanFebMarAprMayJunJulAugSepOctNovDec";
	int day, year, hour, minute, second;
	char name[4];
	if (text == NULL || sscanf(text, "%*3s, %2d %3s %4d %2d:%2d:%2d", &day,
			name, &year, &hour, &minute, &second) != 6
		|| strlen(name) != 3) {
		return 0;
	}
	const char* const found = strstr(kMonths, name);
	if (found == NULL || (found - kMonths) % 3 != 0)
		return 0;
	char iso[80];
	snprintf(iso, sizeof(iso), "%04d-%02d-%02dT%02d:%02d:%02d", year,
		(int)(found - kMonths) / 3 + 1, day, hour, minute, second);
	return read_time(iso);
}


// #pragma mark - people


PersonRef
read_person(const BMessage& json)
{
	std::shared_ptr<Person> person = std::make_shared<Person>();
	person->id = get_id(json, "id");
	if (person->id.IsEmpty())
		return NULL;
	person->address = get_line(json, "acct", kLongestAddress);
	person->user = get_line(json, "username", kLongestAddress);
	if (person->user.IsEmpty())
		person->user = person->address;
	person->web = get_web(json, "url");
	if (person->address.FindFirst('@') < 0) {
		// a person of this server
		const BString host = web_host(person->web);
		if (!host.IsEmpty())
			person->address << '@' << host;
	}
	person->name = get_line(json, "display_name", kLongestName);
	if (person->name.IsEmpty())
		person->name = person->user;
	person->picture = get_web(json, "avatar_static");
	if (person->picture.IsEmpty())
		person->picture = get_web(json, "avatar");
	person->banner = get_web(json, "header_static");
	if (person->banner.IsEmpty())
		person->banner = get_web(json, "header");
	person->about.SetTo(json.GetString("note", ""));
	each_in(json, "fields", kMostFields, [&](const BMessage& item) {
		Person::Field field;
		field.name = get_line(item, "name", kLongestName);
		field.value.SetTo(item.GetString("value", ""));
		if (!field.name.IsEmpty() || !field.value.text.IsEmpty())
			person->fields.push_back(field);
	});
	person->posts = get_count(json, "statuses_count");
	person->following = get_count(json, "following_count");
	person->followers = get_count(json, "followers_count");
	person->locked = json.GetBool("locked", false);
	person->bot = json.GetBool("bot", false);
	return person;
}


Relation
read_relation(const BMessage& json)
{
	Relation relation;
	relation.id = get_id(json, "id");
	relation.following = json.GetBool("following", false);
	relation.followedBy = json.GetBool("followed_by", false);
	relation.requested = json.GetBool("requested", false);
	relation.muting = json.GetBool("muting", false);
	relation.blocking = json.GetBool("blocking", false);
	relation.known = !relation.id.IsEmpty();
	return relation;
}


// #pragma mark - posts


const char*
visibility_name(post_visibility visibility)
{
	switch (visibility) {
		case VISIBLE_PUBLIC:
			return "public";
		case VISIBLE_UNLISTED:
			return "unlisted";
		case VISIBLE_FOLLOWERS:
			return "private";
		default:
			return "direct";
	}
}


static post_visibility
read_visibility(const char* name)
{
	if (strcmp(name, "public") == 0)
		return VISIBLE_PUBLIC;
	if (strcmp(name, "unlisted") == 0)
		return VISIBLE_UNLISTED;
	if (strcmp(name, "private") == 0)
		return VISIBLE_FOLLOWERS;
	return VISIBLE_DIRECT;
}


bool
read_media(const BMessage& json, Media* media)
{
	media->id = get_id(json, "id");
	if (media->id.IsEmpty())
		return false;
	const BString kind = json.GetString("type", "");
	media->kind = kind == "image" ? MEDIA_PICTURE
		: kind == "gifv" ? MEDIA_MOVING : kind == "video" ? MEDIA_VIDEO
		: kind == "audio" ? MEDIA_SOUND : MEDIA_OTHER;
	media->address = get_web(json, "url");
	if (media->address.IsEmpty())
		media->address = get_web(json, "remote_url");
	media->preview = get_web(json, "preview_url");
	if (media->preview.IsEmpty() && media->kind == MEDIA_PICTURE)
		media->preview = media->address;
	media->description = clean_text(json.GetString("description", ""),
		kLongestDescription);
	BMessage meta;
	BMessage size;
	if (json.FindMessage("meta", &meta) == B_OK
		&& (meta.FindMessage("small", &size) == B_OK
			|| meta.FindMessage("original", &size) == B_OK)) {
		const double width = size.GetDouble("width", 0);
		const double height = size.GetDouble("height", 0);
		if (isfinite(width) && isfinite(height) && width >= 1 && height >= 1)
			media->aspect = fmin(fmax(width / height, 0.25), 4);
	}
	return true;
}


std::shared_ptr<Poll>
read_poll(const BMessage& json)
{
	std::shared_ptr<Poll> poll = std::make_shared<Poll>();
	poll->id = get_id(json, "id");
	each_in(json, "options", kMostOptions, [&](const BMessage& item) {
		Poll::Option option;
		option.title = get_line(item, "title", kLongestName);
		option.votes = get_count(item, "votes_count", 0, kHighestCount, -1);
		poll->options.push_back(option);
	});
	if (poll->id.IsEmpty() || poll->options.empty())
		return NULL;
	poll->votes = get_count(json, "votes_count");
	poll->voters = get_count(json, "voters_count", 0, kHighestCount, -1);
	poll->ended = json.GetBool("expired", false);
	poll->multiple = json.GetBool("multiple", false);
	poll->voted = json.GetBool("voted", false);
	BMessage own;
	if (json.FindMessage("own_votes", &own) == B_OK) {
		for (int32 i = 0; i < kMostOptions; i++) {
			char name[12];
			snprintf(name, sizeof(name), "%" B_PRId32, i);
			const int64 index = get_count(own, name, -1, kMostOptions, -1);
			if (index < 0)
				break;
			if (index < (int64)poll->options.size())
				poll->options[index].own = true;
		}
	}
	return poll;
}


static PostRef
read_post(const BMessage& json, bool inside)
{
	PostRef post = std::make_shared<Post>();
	post->id = get_id(json, "id");
	BMessage part;
	if (post->id.IsEmpty() || json.FindMessage("account", &part) != B_OK)
		return NULL;
	post->author = read_person(part);
	if (post->author == NULL)
		return NULL;
	post->timelineId = post->id;

	BMessage boosted;
	if (!inside && json.FindMessage("reblog", &boosted) == B_OK) {
		PostRef original = read_post(boosted, true);
		if (original == NULL)
			return NULL;
		original->booster = post->author;
		original->timelineId = post->id;
		return original;
	}

	BMessage quote;
	if (json.FindMessage("quote", &quote) == B_OK) {
		// GoToSocial and others put the post itself here
		BMessage quoted;
		const bool wrapped = quote.FindMessage("quoted_status", &quoted) == B_OK;
		if (!inside && (wrapped || quote.HasMessage("account")))
			post->quote = read_post(wrapped ? quoted : quote, true);
		// one that quotes itself would have no end
		if (post->quote != NULL && post->quote->id == post->id)
			post->quote = NULL;
		post->quoteGone = post->quote == NULL;
	}

	post->created = read_time(json.GetString("created_at", NULL));
	post->edited = read_time(json.GetString("edited_at", NULL));
	post->text.SetTo(json.GetString("content", ""), post->quote != NULL);
	post->warning = get_line(json, "spoiler_text", kLongestWarning);
	post->sensitive = json.GetBool("sensitive", false);
	post->visibility = read_visibility(json.GetString("visibility", ""));
	post->web = get_web(json, "url");
	if (post->web.IsEmpty())
		post->web = get_web(json, "uri");
	post->language = get_line(json, "language", 16);
	post->replyTo = get_id(json, "in_reply_to_id");
	post->replyToPerson = get_id(json, "in_reply_to_account_id");
	post->replies = get_count(json, "replies_count");
	post->boosts = get_count(json, "reblogs_count");
	post->likes = get_count(json, "favourites_count");
	post->boosted = json.GetBool("reblogged", false);
	post->liked = json.GetBool("favourited", false);
	post->saved = json.GetBool("bookmarked", false);
	post->muted = json.GetBool("muted", false);
	BMessage approval;
	if (json.FindMessage("quote_approval", &approval) == B_OK) {
		const BString now = approval.GetString("current_user", "");
		post->canQuote = now == "automatic" || now == "manual";
	}
	each_in(json, "media_attachments", kMostMedia, [&](const BMessage& item) {
		Media media;
		if (read_media(item, &media))
			post->media.push_back(media);
	});
	each_in(json, "mentions", kMostMentions, [&](const BMessage& item) {
		Post::Mention mention;
		mention.id = get_id(item, "id");
		mention.address = get_line(item, "acct", kLongestAddress);
		mention.web = get_web(item, "url");
		if (!mention.address.IsEmpty())
			post->mentions.push_back(mention);
	});
	if (json.FindMessage("poll", &part) == B_OK)
		post->poll = read_poll(part);
	return post;
}


PostRef
read_post(const BMessage& json)
{
	return read_post(json, false);
}


bool
read_conversation(const BMessage& json, Conversation* conversation)
{
	conversation->id = get_id(json, "id");
	conversation->unread = json.GetBool("unread", false);
	conversation->people.clear();
	each_in(json, "accounts", kMostPeople, [&](const BMessage& item) {
		const PersonRef person = read_person(item);
		if (person != NULL)
			conversation->people.push_back(person);
	});
	BMessage last;
	conversation->last = json.FindMessage("last_status", &last) == B_OK
		? read_post(last) : NULL;
	return !conversation->id.IsEmpty() && conversation->last != NULL;
}


// #pragma mark - notifications


static bool
read_kind(const char* name, notification_kind* kind)
{
	static const struct {
		const char*			name;
		notification_kind	kind;
	} kKinds[] = { { "mention", NOTIFY_MENTION }, { "favourite", NOTIFY_LIKE },
		{ "reblog", NOTIFY_BOOST }, { "follow", NOTIFY_FOLLOW },
		{ "follow_request", NOTIFY_REQUEST }, { "poll", NOTIFY_POLL },
		{ "status", NOTIFY_POST }, { "update", NOTIFY_UPDATE },
		{ "quote", NOTIFY_QUOTE } };
	for (size_t i = 0; i < sizeof(kKinds) / sizeof(kKinds[0]); i++) {
		if (strcmp(name, kKinds[i].name) == 0) {
			*kind = kKinds[i].kind;
			return true;
		}
	}
	return false;
}


static bool
needs_post(notification_kind kind)
{
	return kind != NOTIFY_FOLLOW && kind != NOTIFY_REQUEST;
}


void
read_notifications(const BMessage& json,
	std::vector<Notification>* notifications)
{
	BMessage groups;
	if (json.FindMessage("notification_groups", &groups) != B_OK) {
		each_in_list(json, kMostInList, [&](const BMessage& item) {
			Notification one;
			one.newest = get_id(item, "id");
			one.oldest = one.newest;
			one.key = one.newest;
			one.created = read_time(item.GetString("created_at", NULL));
			BMessage part;
			if (one.newest.IsEmpty()
				|| !read_kind(item.GetString("type", ""), &one.kind)) {
				return;
			}
			if (item.FindMessage("account", &part) == B_OK) {
				const PersonRef person = read_person(part);
				if (person != NULL)
					one.people.push_back(person);
			}
			if (item.FindMessage("status", &part) == B_OK)
				one.post = read_post(part);
			if (!one.people.empty()
				&& (one.post != NULL || !needs_post(one.kind))) {
				notifications->push_back(one);
			}
		});
		return;
	}

	std::map<BString, PersonRef> people;
	std::map<BString, PostRef> posts;
	each_in(json, "accounts", kMostInList * 8, [&](const BMessage& item) {
		const PersonRef person = read_person(item);
		if (person != NULL)
			people[person->id] = person;
	});
	each_in(json, "statuses", kMostInList, [&](const BMessage& item) {
		const PostRef post = read_post(item);
		if (post != NULL)
			posts[post->timelineId] = post;
	});
	each_in_list(groups, kMostInList, [&](const BMessage& item) {
		Notification group;
		if (!read_kind(item.GetString("type", ""), &group.kind))
			return;
		group.key = get_line(item, "group_key", 200);
		group.newest = get_id(item, "page_max_id");
		group.oldest = get_id(item, "page_min_id");
		if (group.newest.IsEmpty()) {
			// it is a number in the form without pages
			const int64 id = get_count(item, "most_recent_notification_id", 0,
				1LL << 53, 0);
			if (id > 0)
				group.newest << id;
			else
				group.newest = get_id(item, "most_recent_notification_id");
		}
		if (group.oldest.IsEmpty())
			group.oldest = group.newest;
		if (group.newest.IsEmpty())
			return;
		if (group.key.IsEmpty())
			group.key = group.newest;
		group.created = read_time(
			item.GetString("latest_page_notification_at", NULL));
		group.count = get_count(item, "notifications_count", 1, kHighestCount,
			1);
		BMessage ids;
		if (item.FindMessage("sample_account_ids", &ids) == B_OK) {
			for (int32 i = 0; i < kMostPeople; i++) {
				char name[12];
				snprintf(name, sizeof(name), "%" B_PRId32, i);
				const char* id;
				if (ids.FindString(name, &id) != B_OK)
					break;
				const std::map<BString, PersonRef>::const_iterator found
					= people.find(id);
				if (found != people.end())
					group.people.push_back(found->second);
			}
		}
		const std::map<BString, PostRef>::const_iterator found
			= posts.find(item.GetString("status_id", ""));
		if (found != posts.end())
			group.post = found->second;
		if (!group.people.empty()
			&& (group.post != NULL || !needs_post(group.kind))) {
			notifications->push_back(group);
		}
	});
}


// #pragma mark - Server


void
Server::Read(const BMessage& json)
{
	BMessage configuration;
	json.FindMessage("configuration", &configuration);
	BMessage part;
	if (configuration.FindMessage("statuses", &part) == B_OK) {
		longestPost = get_count(part, "max_characters", 1, 1000000, 500);
		mostMedia = get_count(part, "max_media_attachments", 0, kMostMedia, 4);
		linkLength = get_count(part, "characters_reserved_per_url", 1, 1000,
			23);
	}
	if (configuration.FindMessage("media_attachments", &part) == B_OK) {
		longestDescription = get_count(part, "description_limit", 1, 100000,
			1500);
		largestPicture = get_count(part, "image_size_limit", 1, 1LL << 30,
			largestPicture);
		largestVideo = get_count(part, "video_size_limit", 1, 1LL << 32,
			largestVideo);
		types.clear();
		BMessage list;
		if (part.FindMessage("supported_mime_types", &list) == B_OK) {
			for (int32 i = 0; i < 100; i++) {
				char name[12];
				snprintf(name, sizeof(name), "%" B_PRId32, i);
				const char* type;
				if (list.FindString(name, &type) != B_OK)
					break;
				types.push_back(clean_line(type, 80));
			}
		}
	}
	if (configuration.FindMessage("translation", &part) == B_OK)
		translates = part.GetBool("enabled", false);
	if (json.FindMessage("api_versions", &part) == B_OK)
		version = get_count(part, "mastodon", 0, 1000000, 0);
}
