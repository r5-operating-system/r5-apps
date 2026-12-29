/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What a server tells about: people, posts, notifications. Read from its
 * JSON, with a limit for every size and count. A thing without an id is not
 * read at all; anything else that is missing or wrong is empty.
 */
#ifndef MODEL_H
#define MODEL_H


#include <Message.h>
#include <String.h>

#include <functional>
#include <memory>
#include <vector>

#include "PostText.h"


struct Person {
	struct Field {
		BString		name;
		PostText	value;
	};

	BString				id;
	BString				name;
	BString				address;
		// "mara@meadow.example", without the first @
	BString				user;
		// "mara"
	BString				picture;
	BString				banner;
	BString				web;
	PostText			about;
	std::vector<Field>	fields;
	int64				posts = 0;
	int64				following = 0;
	int64				followers = 0;
	bool				locked = false;
	bool				bot = false;
};

typedef std::shared_ptr<const Person> PersonRef;


enum media_kind {
	MEDIA_PICTURE,
	MEDIA_MOVING,
	MEDIA_VIDEO,
	MEDIA_SOUND,
	MEDIA_OTHER
};


struct Media {
	BString				id;
	media_kind			kind = MEDIA_OTHER;
	BString				address;
	BString				preview;
	BString				description;
	float				aspect = 16.0f / 9;
		// the width for a height of 1, from 0.25 to 4
};


struct Poll {
	struct Option {
		BString			title;
		int64			votes = -1;
			// -1: not told yet
		bool			own = false;
	};

	BString				id;
	std::vector<Option>	options;
	int64				votes = 0;
	int64				voters = -1;
	bool				ended = false;
	bool				multiple = false;
	bool				voted = false;
};


enum post_visibility {
	VISIBLE_PUBLIC,
	VISIBLE_UNLISTED,
	VISIBLE_FOLLOWERS,
	VISIBLE_DIRECT
};

const char*	visibility_name(post_visibility visibility);
	// what the server calls it


struct Post;
typedef std::shared_ptr<Post> PostRef;


struct Post {
	struct Mention {
		BString			address;
		BString			web;
		BString			id;
	};

	BString				id;
	PersonRef			author;
	time_t				created = 0;
	time_t				edited = 0;
	PostText			text;
	BString				warning;
	bool				sensitive = false;
	post_visibility		visibility = VISIBLE_DIRECT;
		// what is not known is not shown to more people
	BString				web;
	BString				language;
	BString				replyTo;
	BString				replyToPerson;
	int64				replies = 0;
	int64				boosts = 0;
	int64				likes = 0;
	bool				boosted = false;
	bool				liked = false;
	bool				saved = false;
	bool				muted = false;
	bool				canQuote = false;
	std::vector<Media>	media;
	std::vector<Mention> mentions;
	std::shared_ptr<Poll> poll;
	PostRef				quote;
	bool				quoteGone = false;

	// Someone else brought it into the timeline.
	PersonRef			booster;
	BString				timelineId;
		// the id by which the timeline is ordered: that of the boost, if any
};


enum notification_kind {
	NOTIFY_MENTION,
	NOTIFY_LIKE,
	NOTIFY_BOOST,
	NOTIFY_FOLLOW,
	NOTIFY_REQUEST,
	NOTIFY_POLL,
	NOTIFY_POST,
	NOTIFY_UPDATE,
	NOTIFY_QUOTE
};


struct Notification {
	BString				key;
		// of its group
	BString				newest;
		// the id of the newest one in it
	BString				oldest;
	notification_kind	kind = NOTIFY_MENTION;
	time_t				created = 0;
	int64				count = 1;
	std::vector<PersonRef> people;
	PostRef				post;
};


struct Conversation {
	BString				id;
	bool				unread = false;
	std::vector<PersonRef> people;
	PostRef				last;
};


struct Relation {
	BString				id;
	bool				following = false;
	bool				followedBy = false;
	bool				requested = false;
	bool				muting = false;
	bool				blocking = false;
	bool				known = false;
};


struct FeedName {
	BString				id;
	BString				name;
};


// What the server can do and how much it takes.
struct Server {
	int32				longestPost = 500;
	int32				linkLength = 23;
	int32				mostMedia = 4;
	int32				longestDescription = 1500;
	int64				largestPicture = 16 * 1024 * 1024;
	int64				largestVideo = 99 * 1024 * 1024;
	std::vector<BString> types;
	int32				version = 0;
		// of the interface; 7 has quotes
	bool				translates = false;

	void				Read(const BMessage& json);
};


PersonRef	read_person(const BMessage& json);
PostRef		read_post(const BMessage& json);
	// What it quotes has no quote of its own, and is never the post itself.
bool		read_media(const BMessage& json, Media* media);
std::shared_ptr<Poll> read_poll(const BMessage& json);
bool		read_conversation(const BMessage& json, Conversation* conversation);
Relation	read_relation(const BMessage& json);

// Both forms: version 2 in groups, version 1 one by one.
void		read_notifications(const BMessage& json,
				std::vector<Notification>* notifications);

// Calls "read" with each object of a JSON list, at most "most".
void		each_in_list(const BMessage& list, int32 most,
				const std::function<void(const BMessage&)>& read);

// "2026-12-29T09:30:00.000Z", in seconds; 0 when it is not a time.
time_t		read_time(const char* text);
time_t		read_http_time(const char* text);
	// "Tue, 29 Dec 2026 09:30:00 GMT"; 0 when it is something else


// Keeps the first "most". True when something was cut off.
template<typename Type>
bool
cut_list(std::vector<Type>* list, size_t most)
{
	if (list->size() <= most)
		return false;
	list->resize(most);
	return true;
}


#endif	// MODEL_H
