/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of Postan: the places at the left, the posts, and beside them
 * the conversation or the person that was opened.
 */
#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H


#include <Window.h>

#include <map>
#include <memory>
#include <set>
#include <vector>

#include "Client.h"
#include "Courier.h"
#include "Postan.h"
#include "PostList.h"


class BButton;
class BGroupLayout;
class BLayoutItem;
class BMenu;
class BMenuItem;
class BMessageRunner;
class BScrollView;
class BStringView;
class ComposeView;
class ComposeWindow;
class NewItemsView;
class StatusView;

namespace BAppearanceKit {
	class BIconView;
	class BChromeMenuBar;
	class BChromeView;
	class BSegmentedControl;
	class BSourceListItem;
	class BSourceListView;
	class BTextField;
	class BToolButton;
}


class MainWindow : public BWindow, public PostListListener {
public:
								MainWindow();
	virtual						~MainWindow();

	virtual	void				Show();
	virtual	void				MenusBeginning();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				ScreenChanged(BRect frame,
									color_space space);
	virtual	void				WindowActivated(bool active);
	virtual	bool				QuitRequested();

	// PostListListener
	virtual	void				RowOpened(PostList* list, RowRef row);
	virtual	void				SpotPressed(PostList* list, RowRef row,
									const Spot& spot, BPoint screen);
	virtual	void				MenuAsked(PostList* list, RowRef row,
									BPoint screen);
	virtual	void				ProfileButton(PostList* list, RowRef row,
									bool follow);
	virtual	void				ProfileTab(PostList* list, RowRef row,
									int32 tab);
	virtual	void				EndReached(PostList* list);
	virtual	void				EmptyButton(PostList* list);
	virtual	void				SelectionChanged(PostList* list);

private:
	// What is in one of the two lists.
			struct Feed {
				BString			place;
					// "home", "tag/bicycles", "thread/109", "person/42"
				BString			title;
				AccountRef		account;
				page_kind		kind = PAGE_POSTS;
				int32			tab = 0;
				std::vector<RowRef> rows;
				std::vector<RowRef> fresh;
				bool			freshCut = false;
					// there are posts between them and the rows
					// came by themselves, and wait until somebody asks
				BString			older;
				BString			selected;
				float			offset = 0;
				PostRef			about;
				bool			loaded = false;
				bool			loading = false;
				bool			failed = false;
				int32			load = 0;
					// an answer to an earlier question is not looked at
			};
			typedef std::shared_ptr<Feed> FeedRef;

			enum note { NOTE_NONE, NOTE_OFFLINE, NOTE_SIGN_IN, NOTE_ERROR };

			struct Stream;

			struct Target {
				PostList*		list = NULL;
				RowRef			row;
				AccountRef		account;
				PostRef			post;
				PersonRef		person;
			};

	// Building
			void				_BuildMenus();
			void				_FillPostMenu(BMenu* menu, bool shortcuts);
			void				_UpdatePostMenu(BMenu* menu,
									const Target& target);
			void				_UpdateIcons();
			void				_RestoreFrame();
			void				_SaveSettings();

	// Accounts
			void				_LoadAccounts();
			void				_LoadAccount(const AccountRef& account);
			AccountRef			_AccountFor(const char* id) const;
			void				_FillPlaces();
			void				_ShowCounts();
			void				_SignOut(const BString& account);

	// Places
			void				_GoTo(const AccountRef& account,
									const char* place);
			FeedRef				_PageFor(const AccountRef& account,
									const BString& place);
			BString				_PathFor(const Feed& page) const;
			void				_Load(const FeedRef& page, bool more);
			void				_LoadExplore(const FeedRef& page);
			void				_LoadPerson(const FeedRef& page);
			void				_LoadThread(const FeedRef& page);
			void				_LoadSearch(const FeedRef& page);
			void				_Refresh(const FeedRef& page, bool asked);
			void				_ShowFresh();
			bool				_Loaded(const FeedRef& page, int32 load,
									const Answer& answer);
				// false when nobody waits for it any more
			void				_ShowPage(const FeedRef& page,
									bool opened = false);
			void				_KeepPlace();
			void				_ShowState(PostList* list,
									const FeedRef& page);
			std::vector<RowRef>	_Visible(const Feed& page) const;
			RowRef				_PostRow(const PostRef& post) const;
			std::vector<RowRef>	_RowsOf(const Feed& page,
									const Page& loaded) const;
			void				_Merge(const FeedRef& page,
									const Page& loaded, bool more);
			void				_ShowHeader();

	// The side
			void				_OpenSide(const FeedRef& page);
			void				_CloseSide();
			void				_Back();
			void				_ShowSide(bool show);
			void				_OpenThread(const AccountRef& account,
									const PostRef& post, bool reply = false);
			void				_OpenPerson(const AccountRef& account,
									const PersonRef& person);
			void				_OpenPersonID(const AccountRef& account,
									const BString& id, const BString& name);
			void				_OpenTag(const AccountRef& account,
									const BString& tag);
			void				_ShowReplyBar();

	// By itself
			void				_CheckAll(bool asked);
			void				_CheckNotifications(
									const AccountRef& account);
			void				_CheckMessages(const AccountRef& account);
			void				_Notify(const AccountRef& account,
									const Notification& notification);
			void				_MarkNotificationsRead(bool send = true);
			void				_StartStream(const AccountRef& account);
			void				_StreamEvent(BMessage* message);
			void				_LookAt(const BString& account,
									const char* what);
			void				_CheckAnswer(const AccountRef& account,
									const Answer& answer);
			void				_ShowNote(note note, const char* text = NULL);
			void				_ShowStatus();

	// Posts and people
			Target				_Target() const;
			Target				_TargetOf(PostList* list,
									const RowRef& row) const;
			void				_ForEachPost(const AccountRef& account,
									const BString& id,
									const std::function<void(Post& post,
										bool quoted)>& change);
			void				_LoadPost(const AccountRef& account,
									const BString& id);
			bool				_HasPost(const AccountRef& account,
									const BString& id);
			void				_ShowCompose(ComposeWindow* window);
			void				_ReplacePost(const AccountRef& account,
									const PostRef& post);
			void				_RemovePost(const AccountRef& account,
									const BString& id);
			void				_Toggle(const Target& target,
									const char* on, const char* off,
									bool Post::* flag, int64 Post::* count);
			void				_ChangePerson(const AccountRef& account,
									const PersonRef& person,
									const char* what);
			void				_Vote(const Target& target);
			void				_Translate(const Target& target);
			void				_OpenLink(const Target& target,
									const TextLink& link);
			void				_OpenMedia(const Media& media);
			void				_PostCommand(uint32 command,
									const Target& target);
			void				_Compose(const AccountRef& account,
									const PostRef& post, uint32 command);
			void				_DeletePost(const AccountRef& account,
									const PostRef& post, bool redraft);
			void				_Search();
			void				_ActionFailed(const AccountRef& account,
									const Answer& answer);

			Settings			fSettings;
			BMessage			fSaved;
			std::vector<AccountRef> fAccounts;
			AccountRef			fAccount;
			std::map<BString, FeedRef> fPages;
			FeedRef				fPage;
			std::vector<FeedRef> fSide;
			std::map<BString, BString> fNewest;
				// the newest notification that was told, by account
			std::map<BString, std::shared_ptr<Stream>> fStreams;
			std::set<BString>	fDue;
				// account and event: to look at in a moment
			std::set<BString>	fBusy;
				// what was asked for and has no answer yet
			time_t				fUpdated;
			note				fNoteKind;
			int32				fTicks;

			BAppearanceKit::BChromeMenuBar* fMenuBar;
			BAppearanceKit::BChromeView* fToolBar;
			BAppearanceKit::BToolButton* fNewButton;
			BAppearanceKit::BToolButton* fCheckButton;
			BAppearanceKit::BSourceListView* fPlaces;
			BAppearanceKit::BTextField* fSearch;
			BView*				fNote;
			BAppearanceKit::BIconView* fNoteIcon;
			BStringView*		fNoteText;
			BButton*			fNoteButton;
			BView*				fHeader;
			BAppearanceKit::BSegmentedControl* fNotifyTabs;
			BAppearanceKit::BSegmentedControl* fPublicTabs;
			NewItemsView*		fNewItems;
			PostList*			fList;
			BView*				fCenter;
			BView*				fSources;
			BView*				fSideView;
			BAppearanceKit::BToolButton* fBackButton;
			BStringView*		fSideTitle;
			PostList*			fSideList;
			BView*				fReplyBar;
			ComposeView*		fReply;
			StatusView*			fStatus;
			BGroupLayout*		fColumns;
			BLayoutItem*		fSideItem;
			float				fGrown;
				// by how much the side made the window wider

			std::vector<BMenuItem*> fNeedAccount;
			std::vector<BMenuItem*> fPlaceItems;
			BMenuItem*			fShowBoosts;
			BMenuItem*			fShowReplies;
			BMenuItem*			fCloseSide;
			BMenuItem*			fUndo;
			BMenuItem*			fRedo;
			BMenu*				fPostMenu;
			Target				fMenuTarget;
			std::vector<BMessenger> fComposing;
			PostRef				fDelete;
				// the one that was asked about
			BMessageRunner*		fTimer;
			Courier				fCourier;
			Courier				fActions;
				// what somebody did does not wait for a slow page
};


#endif	// MAIN_WINDOW_H
