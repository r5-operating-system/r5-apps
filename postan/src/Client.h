/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What Postan asks of a server. Everything here waits for the network: only
 * for the work of a Courier.
 */
#ifndef CLIENT_H
#define CLIENT_H


#include "Model.h"
#include "Net.h"


// Of one account, as the window shows it.
struct Account {
	BString				id;
		// in Online accounts
	BString				name;
	BString				address;
	BString				server;
		// its name
	BString				serverAddress;
		// "https://..."
	PersonRef			me;
	Server				limits;
	std::vector<FeedName> feeds;
	std::vector<BString> tags;
	BString				readUpTo;
		// the newest notification that was seen, on any computer
	int32				unread = 0;
	int32				unreadMessages = 0;
	post_visibility		visibility = VISIBLE_PUBLIC;
	bool				sensitive = false;
	BString				language;
		// what was chosen at the server for new posts
	bool				loaded = false;
	bool				signedOut = false;
	bool				streams = false;
};

typedef std::shared_ptr<Account> AccountRef;


enum page_kind {
	PAGE_POSTS,
	PAGE_NOTIFICATIONS,
	PAGE_CONVERSATIONS,
	PAGE_TAGS,
	PAGE_PEOPLE
};


struct Page {
	Answer				answer;
	std::vector<PostRef> posts;
	std::vector<Notification> notifications;
	std::vector<Conversation> conversations;
	std::vector<PersonRef> people;
	std::vector<BString> tags;
};


// Who it is, what the server takes, custom feeds, hashtags.
Answer		load_account(Account* account, int32* cancelled);

Page		load_page(const BString& account, const char* path,
				page_kind kind, int32* cancelled);

// What is newer than "newest", the newest first. More than one page, but not
// without end.
Page		load_newer(const BString& account, const char* path,
				page_kind kind, const BString& newest, int32* cancelled);

// Notifications of any server: grouped ones, or else one by one.
Page		load_notifications(const BString& account, bool mentions,
				const BString& older, int32* cancelled);

struct Found {
	Answer				answer;
	std::vector<PostRef> posts;
	std::vector<PersonRef> people;
	std::vector<BString> tags;
};

Found		search(const BString& account, const char* text,
				int32* cancelled);

struct Thread {
	Answer				answer;
	PostRef				post;
	std::vector<PostRef> before;
	std::vector<PostRef> after;
};

Thread		load_thread(const BString& account, const BString& post,
				int32* cancelled);

struct Profile {
	Answer				answer;
	PersonRef			person;
	Relation			relation;
};

Profile		load_profile(const BString& account, const BString& person,
				bool own, int32* cancelled);


// #pragma mark - writing


struct DraftMedia {
	BString				path;
	BString				name;
	BString				type;
	BString				id;
		// at the server; "" while it is on its way
	BString				description;
	BString				sentDescription;
	BString				error;
	bool				existing = false;
		// at the server with a post that is edited, or written again
};


struct Draft {
	BString				account;
	BString				me;
		// the id of the person
	BString				text;
	BString				warning;
	bool				sensitive = false;
	post_visibility		visibility = VISIBLE_PUBLIC;
	BString				replyTo;
	BString				quote;
	BString				edit;
		// the id of the post that is changed
	BString				language;
	std::vector<DraftMedia> media;

	// Of an earlier try that may have arrived.
	BString				key;
	BString				sentText;
	BString				sentBody;
	BString				sentQuote;
	post_visibility		sentVisibility = VISIBLE_PUBLIC;
	bigtime_t			firstTry = 0;
	bool				unsure = false;
};


// A post as it is at the server, to change it or to write it again.
void		fill_draft(Draft* draft, const Post& post);

// Whether something is gone when nobody publishes this. "start" is what was
// in the text before the person wrote anything.
bool		is_worth_keeping(const Draft& draft, const BString& text,
				const BString& start);

// Files are at one server only. Gives back those that have to go to the new
// one, with their descriptions.
std::vector<DraftMedia> move_draft(Draft* draft, const BString& account,
				const BString& me);


struct Published {
	Answer				answer;
	PostRef				post;
	Draft				draft;
		// with what has to be kept for the next try
	bool				alreadyThere = false;
		// An earlier try did arrive, and who sees the post or what it quotes
		// was changed since. A server cannot change that, so nothing was
		// done. The next try looks again: the person may have deleted it.
};


// Puts the post there once, also when it is tried again.
Published	publish(const Draft& draft, int32* cancelled);

// Sends a picture; "id" or "error" is then set.
Answer		upload_media(const BString& account, DraftMedia* media,
				int32* cancelled);

// Something that is done with a post or a person: "POST", with no body, or
// "DELETE".
Answer		change(const BString& account, const char* method,
				const char* path, int32* cancelled,
				const BString& body = BString());

// The text of a post as it was written, to change it.
Answer		load_source(const BString& account, const BString& post,
				BString* text, BString* warning, int32* cancelled);

// The post as it is now.
Answer		load_post(const BString& account, const BString& id,
				PostRef* post, int32* cancelled);


// #pragma mark - new posts by themselves


// Keeps a connection open and calls "event" with the name of what happened,
// and with the id for "delete" and "status.update". Returns when it is cancelled, or when the
// server does not do this at this address.
void		listen(const BString& account,
				const std::function<void(const char* event,
					const BString& id)>& event, int32* cancelled);

// Takes the lines of such a connection, in pieces of any size.
class EventReader {
public:
			typedef std::function<void(const char* event,
				const BString& id)> Listener;

								EventReader(const Listener& event);

			bool				Read(const char* data, size_t size);

private:
			void				_Line();

			std::function<void(const char*, const BString&)> fEvent;
			BString				fLine;
			BString				fName;
			BString				fData;
};


#endif	// CLIENT_H
