/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of Postan. What waits for the network is work for a Courier; the
 * closure it gives back runs in the window's thread.
 */


#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Catalog.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <Invoker.h>
#include <LayoutBuilder.h>
#include <LayoutItem.h>
#include <Menu.h>
#include <MenuItem.h>
#include <MessageFilter.h>
#include <MessageRunner.h>
#include <Notification.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollView.h>
#include <SeparatorItem.h>
#include <SeparatorView.h>
#include <StringView.h>
#include <TextView.h>
#include <TimeFormat.h>

#include <ChromeView.h>
#include <OnlineAccounts.h>
#include <R5IconView.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <SegmentedControl.h>
#include <SourceListView.h>
#include <TextField.h>
#include <Themes.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include <math.h>
#include <time.h>

#include <algorithm>

#include "AppParts.h"
#include "Checks.h"
#include "ComposeView.h"
#include "ComposeWindow.h"
#include "Icons.h"
#include "PostanSettings.h"
#include "ReportWindow.h"
#include "SignInWindow.h"
#include "WindowParts.h"
#include "Words.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MainWindow"


using namespace BAppearanceKit;
using namespace BOnlineKit;


enum {
	kMsgPlace = 'mwpl',
	kMsgPlaceItem = 'mwpi',
		// "place": string, of the menu
	kMsgNewPost = 'mwnp',
	kMsgCheck = 'mwch',
	kMsgMarkRead = 'mwmr',
	kMsgSearchNow = 'mwse',
	kMsgFocusSearch = 'mwfs',
	kMsgShowBoosts = 'mwsb',
	kMsgShowReplies = 'mwsr',
	kMsgToTop = 'mwtt',
	kMsgCloseSide = 'mwcs',
	kMsgBack = 'mwba',
	kMsgNote = 'mwno',
	kMsgNotifyTab = 'mwnt',
	kMsgPublicTab = 'mwpt',
	kMsgNewItems = 'mwni',
	kMsgTick = 'mwti',
	kMsgStream = 'mwst',
	kMsgDue = 'mwdu',
	kMsgSignOutAnswer = 'mwso',
	kMsgDeleteAnswer = 'mwda',
	kMsgBlockAnswer = 'mwbl',

	kMsgReply = 'mpre',
	kMsgBoost = 'mpbo',
	kMsgQuote = 'mpqu',
	kMsgLike = 'mpli',
	kMsgSave = 'mpsa',
	kMsgTranslate = 'mptr',
	kMsgCopyLink = 'mpcl',
	kMsgOpenPost = 'mpop',
	kMsgMuteConversation = 'mpmc',
	kMsgMute = 'mpmu',
	kMsgBlock = 'mpbl',
	kMsgReport = 'mprp',
	kMsgEdit = 'mped',
	kMsgRedraft = 'mprd',
	kMsgDelete = 'mpde'
};

static const char* const kSettingsFile = "Postan/Settings";
static const bigtime_t kTick = 60000000;
static const int32 kStreamTicks = 5;
	// with an open connection it is only to be sure
static const size_t kMostRows = 800;
static const bigtime_t kDueDelay = 3000000;

static const struct {
	const char*	place;
	const char*	label;
	icon_id		icon;
} kPlaces[] = {
	{ "home", "home", ICON_HOME },
	{ "messages", "messages", ICON_MAIL },
	{ "notifications", "notifications", ICON_NOTIFICATIONS },
	{ "explore", "explore", ICON_GLOBE },
	{ "public", "feeds", ICON_PEOPLE },
	{ "saved", "saved", ICON_SAVE },
	{ "liked", "liked", ICON_STAR },
	{ "account", "account", ICON_PERSON }
};


struct MainWindow::Stream {
	Courier				courier;
	bool				open = false;

	Stream(BHandler* window) : courier(window) {}
};


// #pragma mark - small views


// "4 new items", above the posts.
class NewItemsView : public BView {
public:
	NewItemsView()
		:
		BView("new items", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE
			| B_SUPPORTS_LAYOUT)
	{
		SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
		SetLowUIColor(B_DOCUMENT_BACKGROUND_COLOR);
		SetExplicitSize(BSize(B_SIZE_UNSET, px(28) - 1));
		SetExplicitMinSize(BSize(0, px(28) - 1));
	}

	void SetCount(int32 count)
	{
		fText = word_count("newItems", count);
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		const BRect bounds = Bounds();
		font_height height;
		GetFontHeight(&height);
		const float side = px(12);
		const float width = side + px(8) + StringWidth(fText);
		const float left = floorf((bounds.Width() + 1 - width) / 2);
		const float base = floorf((bounds.Height() + height.ascent
			- height.descent) / 2);
		const BBitmap* const bitmap = icon(ICON_UP, side);
		if (bitmap != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(bitmap, BPoint(left, floorf((bounds.Height() - side)
				/ 2)));
			SetDrawingMode(B_OP_COPY);
		}
		SetHighUIColor(B_LINK_TEXT_COLOR);
		DrawString(fText, BPoint(left + side + px(8), base));
		SetHighColor(mix_color(ui_color(B_DOCUMENT_BACKGROUND_COLOR),
			ui_color(B_DOCUMENT_TEXT_COLOR), 40));
		StrokeLine(bounds.LeftBottom(), bounds.RightBottom());
	}

	virtual void MouseDown(BPoint where)
	{
		Window()->PostMessage(kMsgNewItems);
	}

private:
	BString	fText;
};


// The dot, the server, and what is at the right.
class StatusView : public BView {
public:
	StatusView()
		:
		BView("status text", B_WILL_DRAW | B_TRANSPARENT_BACKGROUND
			| B_FULL_UPDATE_ON_RESIZE | B_SUPPORTS_LAYOUT),
		fState(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(0, px(23) - 1));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, px(23) - 1));
	}

	// "state": 0 no dot, 1 connected, 2 not
	void Set(int32 state, const BString& left, const BString& right)
	{
		if (state == fState && left == fLeft && right == fRight)
			return;
		fState = state;
		fLeft = left;
		fRight = right;
		if (Parent() != NULL)
			Parent()->Invalidate();
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		BFont font(be_plain_font);
		font.SetSize(be_plain_font->Size() * 11 / 12);
		SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		const BRect bounds = Bounds();
		const float base = floorf((bounds.Height() + height.ascent
			- height.descent) / 2);
		float left = 0;
		if (fState != 0) {
			const rgb_color green = { 53, 168, 83, 255 };
			const rgb_color gray = { 154, 163, 174, 255 };
			const float top = floorf((bounds.Height() + 1 - px(7)) / 2);
			SetHighColor(fState == 1 ? green : gray);
			r5_fill_ellipse(this, BRect(left, top, left + px(7) - 1,
				top + px(7) - 1));
			left += px(15);
		}
		SetDrawingMode(B_OP_OVER);
		SetHighUIColor(B_PANEL_TEXT_COLOR);
		const float width = font.StringWidth(fRight);
		BString text(fLeft);
		font.TruncateString(&text, B_TRUNCATE_END, std::max(bounds.Width()
			- left - width - px(12), 0.0f));
		DrawString(text, BPoint(left, base));
		DrawString(fRight, BPoint(bounds.right - width, base));
	}

private:
	int32	fState;
	BString	fLeft;
	BString	fRight;
};


static filter_result
search_key(BMessage* message, BHandler** target, BMessageFilter* filter)
{
	if (message->GetString("bytes", "")[0] != B_ENTER)
		return B_DISPATCH_MESSAGE;
	filter->Looper()->PostMessage(kMsgSearchNow);
	return B_SKIP_MESSAGE;
}


// #pragma mark - building


MainWindow::MainWindow()
	:
	BWindow(BRect(0, 0, 10, 10), kAppName, B_DOCUMENT_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS
			| B_QUIT_ON_WINDOW_CLOSE),
	fUpdated(0),
	fNoteKind(NOTE_NONE),
	fTicks(0),
	fSideItem(NULL),
	fGrown(0),
	fTimer(NULL),
	fCourier(this),
	fActions(this)
{
	if (read_message(settings_file(kSettingsFile), &fSaved) != B_OK)
		fSaved.MakeEmpty();
	fSettings.Read(fSaved);

	_BuildMenus();
	fToolBar = new BChromeView("toolbar", B_HORIZONTAL, px(4),
		B_CHROME_EDGE_BOTTOM);
	fToolBar->GroupLayout()->SetInsets(px(8), px(3), px(8), px(5));
	fNewButton = new BToolButton("new", word("newPost"),
		new BMessage(kMsgNewPost));
	fCheckButton = new BToolButton("check", B_TRANSLATE("Check"),
		new BMessage(kMsgCheck));
	fCheckButton->SetToolTip(B_TRANSLATE("Check for new posts"));
	BLayoutBuilder::Group<>(fToolBar->GroupLayout())
		.Add(fNewButton)
		.Add(fCheckButton)
		.AddGlue();

	fPlaces = new BSourceListView("places");
	fPlaces->SetSelectionMessage(new BMessage(kMsgPlace));
	BScrollView* const placesScroll = new BScrollView("places scroll",
		fPlaces, 0, false, true, B_NO_BORDER);
	fSearch = new BTextField("search");
	fSearch->SetCompact(true);
	fSearch->SetPlaceholder(word("search"));
	fSearch->TextView()->AddFilter(new BMessageFilter(B_KEY_DOWN,
		search_key));
	BGroupView* const sources = new BGroupView(B_VERTICAL, 0);
	fSources = sources;
	BLayoutBuilder::Group<>(sources)
		.Add(placesScroll, 1)
		.AddGroup(B_VERTICAL)
			.SetInsets(px(8), px(6), px(8), px(8))
			.Add(fSearch)
		.End();
	sources->SetExplicitMinSize(BSize(px(196) - 1, px(200)));
	sources->SetExplicitMaxSize(BSize(px(196) - 1, B_SIZE_UNLIMITED));

	BGroupView* const note = new BGroupView(B_HORIZONTAL, px(10));
	fNote = note;
	fNoteIcon = new BIconView("note icon");
	fNoteText = make_label("note text", "");
	fNoteButton = new BButton("note button", "", new BMessage(kMsgNote));
	BLayoutBuilder::Group<>(note)
		.SetInsets(px(14), px(8), px(14), px(8))
		.Add(fNoteIcon)
		.Add(fNoteText, 1)
		.Add(fNoteButton);

	fNotifyTabs = new BSegmentedControl("notification tabs",
		new BMessage(kMsgNotifyTab));
	fNotifyTabs->AddSegment(word("all"));
	fNotifyTabs->AddSegment(word("mentions"));
	fPublicTabs = new BSegmentedControl("feed tabs",
		new BMessage(kMsgPublicTab));
	fPublicTabs->AddSegment(word("feedAll"));
	fPublicTabs->AddSegment(word("feedLocal"));
	fPublicTabs->AddSegment(word("feedRemote"));
	BGroupView* const header = new BGroupView(B_VERTICAL, 0);
	fHeader = header;
	BLayoutBuilder::Group<>(header)
		.AddGroup(B_HORIZONTAL, 0)
			.SetInsets(px(14), px(4), px(14), px(4))
			.Add(fNotifyTabs)
			.Add(fPublicTabs)
			.AddGlue()
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL, B_PLAIN_BORDER));

	fNewItems = new NewItemsView;
	fList = new PostList("posts", this);
	BScrollView* const listScroll = new BScrollView("posts scroll", fList, 0,
		false, true, B_NO_BORDER);
	BGroupView* const center = new BGroupView(B_VERTICAL, 0);
	fCenter = center;
	BLayoutBuilder::Group<>(center)
		.Add(fNote)
		.Add(fHeader)
		.Add(fNewItems)
		.Add(listScroll, 1);
	center->SetExplicitMinSize(BSize(px(320), px(200)));

	fBackButton = new BToolButton("back", "", new BMessage(kMsgBack));
	fBackButton->SetToolTip(B_TRANSLATE("Back"));
	fSideTitle = make_label("side title", "");
	fSideTitle->SetFont(be_bold_font);
	BToolButton* const close = new BToolButton("close side", R5_GLYPH_CROSS,
		new BMessage(kMsgCloseSide));
	close->SetToolTip(B_TRANSLATE("Close side"));
	fSideList = new PostList("side", this);
	BScrollView* const sideScroll = new BScrollView("side scroll", fSideList,
		0, false, true, B_NO_BORDER);
	fReply = new ComposeView(true);
	fReply->SetFinished([this](const PostRef& post) {
		// the bar is empty; the conversation gets the new post
		if (!fSide.empty())
			_LoadThread(fSide.back());
		_ShowReplyBar();
	});
	BGroupView* const bar = new BGroupView(B_VERTICAL, 0);
	fReplyBar = bar;
	BLayoutBuilder::Group<>(bar)
		.Add(new BSeparatorView(B_HORIZONTAL, B_PLAIN_BORDER))
		.AddGroup(B_VERTICAL)
			.SetInsets(px(14), px(10), px(14), px(10))
			.Add(fReply)
		.End();
	BGroupView* const side = new BGroupView(B_HORIZONTAL, 0);
	fSideView = side;
	BLayoutBuilder::Group<>(side)
		.Add(new BSeparatorView(B_VERTICAL, B_PLAIN_BORDER))
		.AddGroup(B_VERTICAL, 0)
			.AddGroup(B_HORIZONTAL, px(6))
				.SetInsets(px(14), px(4), px(8), px(4))
				.Add(fBackButton)
				.Add(fSideTitle, 1)
				.Add(close)
			.End()
			.Add(new BSeparatorView(B_HORIZONTAL, B_PLAIN_BORDER))
			.Add(sideScroll, 1)
			.Add(fReplyBar)
		.End();
	side->SetExplicitMinSize(BSize(px(320), px(200)));

	BGroupView* const columns = new BGroupView(B_HORIZONTAL, 0);
	fColumns = columns->GroupLayout();
	fColumns->AddView(fSources, 0);
	fColumns->AddView(new BSeparatorView(B_VERTICAL, B_PLAIN_BORDER), 0);
	fColumns->AddView(fCenter, 1);
	fSideItem = fColumns->AddView(fSideView, 1);

	BChromeView* const status = new BChromeView("status bar", B_HORIZONTAL, 0,
		B_CHROME_EDGE_TOP);
	status->GroupLayout()->SetInsets(px(16), 1, px(16), 0);
	fStatus = new StatusView;
	status->GroupLayout()->AddView(fStatus);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar)
		.Add(fToolBar)
		.Add(columns, 1)
		.Add(status);

	fNote->Hide();
	fHeader->Hide();
	fNewItems->Hide();
	fReplyBar->Hide();
	_UpdateIcons();

	BOnlineAccountRoster::Default()->StartWatching(BMessenger(this));
	_LoadAccounts();
	const BMessage tick(kMsgTick);
	fTimer = new BMessageRunner(BMessenger(this), &tick, kTick);
	fList->MakeFocus(true);
}


MainWindow::~MainWindow()
{
	BOnlineAccountRoster::Default()->StopWatching(BMessenger(this));
	delete fTimer;
}


static BMenuItem*
add_item(BMenu* menu, const char* label, uint32 what, char shortcut = 0,
	uint32 modifiers = 0)
{
	BMenuItem* const item = new BMenuItem(label, new BMessage(what), shortcut,
		modifiers);
	menu->AddItem(item);
	return item;
}


void
MainWindow::_BuildMenus()
{
	fMenuBar = new BChromeMenuBar("menu bar");
	fMenuBar->SetBorders(0);
	BMenu* menu = new BMenu(B_TRANSLATE("File"));
	fNeedAccount.push_back(add_item(menu, word("newPost"), kMsgNewPost, 'N'));
	fNeedAccount.push_back(add_item(menu, B_TRANSLATE("Check for new posts"),
		kMsgCheck, 'M'));
	fNeedAccount.push_back(add_item(menu, word("markRead"), kMsgMarkRead));
	menu->AddSeparatorItem();
	add_item(menu, B_TRANSLATE("Add account" B_UTF8_ELLIPSIS),
		kMsgAddAccount);
	add_item(menu, B_TRANSLATE("Settings" B_UTF8_ELLIPSIS),
		kMsgSettingsWindow, ',');
	menu->AddSeparatorItem();
	add_item(menu, B_TRANSLATE("About Postan"), kMsgAbout);
	add_item(menu, B_TRANSLATE("Close"), B_QUIT_REQUESTED, 'W');
	BMenuItem* const quit = add_item(menu, B_TRANSLATE("Quit"),
		B_QUIT_REQUESTED, 'Q');
	fMenuBar->AddItem(menu);
	quit->SetTarget(be_app);

	menu = new BMenu(B_TRANSLATE("Edit"));
	fUndo = add_item(menu, B_TRANSLATE("Undo"), B_UNDO, 'Z');
	fRedo = add_item(menu, B_TRANSLATE("Redo"), B_UNDO, 'Z', B_SHIFT_KEY);
	menu->AddSeparatorItem();
	add_item(menu, B_TRANSLATE("Cut"), B_CUT, 'X');
	add_item(menu, B_TRANSLATE("Copy"), B_COPY, 'C');
	add_item(menu, B_TRANSLATE("Paste"), B_PASTE, 'V');
	add_item(menu, B_TRANSLATE("Select all"), B_SELECT_ALL, 'A');
	target_focus(menu, this);
	menu->AddSeparatorItem();
	add_item(menu, B_TRANSLATE("Search"), kMsgFocusSearch, 'F');
	fMenuBar->AddItem(menu);

	menu = new BMenu(B_TRANSLATE("View"));
	for (size_t i = 0; i < B_COUNT_OF(kPlaces); i++) {
		BMenuItem* const item = add_item(menu, word(kPlaces[i].label),
			kMsgPlaceItem, '1' + i);
		item->Message()->AddString("place", kPlaces[i].place);
		fPlaceItems.push_back(item);
	}
	menu->AddSeparatorItem();
	fShowBoosts = add_item(menu, word("showBoosts"), kMsgShowBoosts);
	fShowReplies = add_item(menu, word("showReplies"), kMsgShowReplies);
	menu->AddSeparatorItem();
	add_item(menu, word("toTop"), kMsgToTop, B_UP_ARROW);
	fCloseSide = add_item(menu, B_TRANSLATE("Close side"), kMsgCloseSide,
		B_ESCAPE, B_NO_COMMAND_KEY);
	fCloseSide->SetEnabled(false);
	fMenuBar->AddItem(menu);

	fPostMenu = new BMenu(B_TRANSLATE("Post"));
	_FillPostMenu(fPostMenu, true);
	fMenuBar->AddItem(fPostMenu);
}


void
MainWindow::_FillPostMenu(BMenu* menu, bool shortcuts)
{
	const struct {
		const char*	label;
		uint32		what;
		char		shortcut;
	} kItems[] = {
		{ word("reply"), kMsgReply, 'R' },
		{ word("boost"), kMsgBoost, 'B' },
		{ word("quote"), kMsgQuote, 0 },
		{ word("like"), kMsgLike, 'L' },
		{ word("save"), kMsgSave, 'D' },
		{ NULL, 0, 0 },
		{ word("translate"), kMsgTranslate, 0 },
		{ word("copyLink"), kMsgCopyLink, 0 },
		{ B_TRANSLATE("Open in browser"), kMsgOpenPost, 0 },
		{ NULL, 0, 0 },
		{ word("muteConversation"), kMsgMuteConversation, 0 },
		{ word("mute"), kMsgMute, 0 },
		{ word("block"), kMsgBlock, 0 },
		{ word("report"), kMsgReport, 0 },
		{ NULL, 0, 0 },
		{ word("editPost"), kMsgEdit, 'E' },
		{ word("redraft"), kMsgRedraft, 0 },
		{ word("delete"), kMsgDelete, 0 }
	};
	for (size_t i = 0; i < B_COUNT_OF(kItems); i++) {
		if (kItems[i].label == NULL)
			menu->AddSeparatorItem();
		else {
			add_item(menu, kItems[i].label, kItems[i].what,
				shortcuts ? kItems[i].shortcut : 0);
		}
	}
}


void
MainWindow::_UpdatePostMenu(BMenu* menu, const Target& target)
{
	const Post* const post = target.post.get();
	const bool any = post != NULL && target.account != NULL
		&& target.account->me != NULL;
	const PersonRef person = any ? post->author : target.person;
	const bool own = any && post->author->id == target.account->me->id;
	const BString name(person != NULL ? person->user : BString());
	const struct {
		uint32		what;
		BString		label;
		bool		enabled;
	} kItems[] = {
		{ kMsgReply, word("reply"), any },
		{ kMsgBoost, word(any && post->boosted ? "unboost" : "boost"), any
			&& (post->visibility <= VISIBLE_UNLISTED
				|| (own && post->visibility == VISIBLE_FOLLOWERS)) },
		{ kMsgQuote, word("quote"), any && post->canQuote
			&& target.account->limits.version >= 7 },
		{ kMsgLike, word(any && post->liked ? "unlike" : "like"), any },
		{ kMsgSave, word(any && post->saved ? "unsave" : "save"), any },
		{ kMsgTranslate, word(any && target.row->translated ? "showOriginal"
			: "translate"), any && target.row->kind == ROW_POST
			&& target.account->limits.translates
			&& post->visibility <= VISIBLE_UNLISTED },
		{ kMsgCopyLink, word("copyLink"), any && !post->web.IsEmpty() },
		{ kMsgOpenPost, B_TRANSLATE("Open in browser"),
			any && !post->web.IsEmpty() },
		{ kMsgMuteConversation, word(any && post->muted
			? "unmuteConversation" : "muteConversation"), any },
		{ kMsgMute, word_with("mute", "name", name), any && !own },
		{ kMsgBlock, word_with("block", "name", name), any && !own },
		{ kMsgReport, word_with("report", "name", name), any && !own },
		// a server takes the poll and its votes away with both
		{ kMsgEdit, word("editPost"), own && post->poll == NULL },
		{ kMsgRedraft, word("redraft"), own && post->poll == NULL },
		{ kMsgDelete, word("delete"), own }
	};
	for (size_t i = 0; i < B_COUNT_OF(kItems); i++) {
		BMenuItem* const item = menu->FindItem(kItems[i].what);
		if (item == NULL)
			continue;
		BString label(kItems[i].label);
		label.ReplaceAll("%name%", "");
		if (label != item->Label())
			item->SetLabel(label);
		item->SetEnabled(kItems[i].enabled);
	}
}


void
MainWindow::_UpdateIcons()
{
	fNewButton->SetIcon(icon(ICON_NEW_POST, px(20)),
		B_CREATE_DISABLED_ICON_BITMAPS);
	fCheckButton->SetIcon(icon(ICON_CHECK, px(20)),
		B_CREATE_DISABLED_ICON_BITMAPS);
	fBackButton->SetIcon(icon(ICON_BACK, px(16)),
		B_CREATE_DISABLED_ICON_BITMAPS);
	fSearch->SetIcon(icon(ICON_SEARCH, px(16)));
	fNoteIcon->SetIcon(icon(ICON_WARNING, px(16)));
}


void
MainWindow::_RestoreFrame()
{
	BRect frame;
	if (fSaved.FindRect("frame", &frame) == B_OK && frame.IsValid()) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
	} else {
		ResizeTo(px(676) - 1, px(688) - 1);
		CenterOnScreen();
	}
	MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
}


void
MainWindow::_SaveSettings()
{
	fSettings.Write(&fSaved);
	BRect frame = Frame();
	frame.right -= fGrown;
	fSaved.RemoveName("frame");
	fSaved.AddRect("frame", frame);
	const BString path(settings_file(kSettingsFile));
	if (!path.IsEmpty())
		write_message(path, fSaved);
}


void
MainWindow::Show()
{
	const bool first = IsHidden();
	BWindow::Show();
	if (!first || !Lock())
		return;
	fSideItem->SetVisible(false);
	Layout(true);
	_RestoreFrame();
	BView* const parts[] = { fMenuBar, fToolBar, FindView("status bar") };
	show_glass(this, parts, 3);
	Unlock();
}


void
MainWindow::ScreenChanged(BRect frame, color_space space)
{
	BWindow::ScreenChanged(frame, space);
	forget_icons();
	_UpdateIcons();
	_FillPlaces();
	fList->PostsChanged();
	fSideList->PostsChanged();
}


void
MainWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	BWindow::DispatchMessage(message, handler);
	if (message->what == B_COLORS_UPDATED && handler == this)
		_UpdateIcons();
}


void
MainWindow::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	if (active && fPage != NULL && fPage->place == "notifications")
		_MarkNotificationsRead();
}


bool
MainWindow::QuitRequested()
{
	if (fReply->IsBusy())
		return false;
	// Windows with a post that was begun ask for themselves.
	while (!fComposing.empty()) {
		const BMessenger window(fComposing.back());
		window.SendMessage(B_QUIT_REQUESTED);
		const bigtime_t end = system_time() + 500000;
		while (window.IsValid() && system_time() < end)
			snooze(10000);
		if (window.IsValid())
			return false;
		fComposing.pop_back();
	}
	if (fReply->HasText()) {
		BAlert* const alert = new BAlert(word("discardTitle"),
			BString(word("discardTitle")) << "\n\n" << word("discardBody"),
			word("deleteDraft"), word("keepDraft"), NULL, B_WIDTH_AS_USUAL,
			B_WARNING_ALERT);
		alert->SetShortcut(1, B_ESCAPE);
		if (alert->Go() != 0)
			return false;
	}
	_SaveSettings();
	return true;
}


// #pragma mark - accounts


AccountRef
MainWindow::_AccountFor(const char* id) const
{
	for (size_t i = 0; i < fAccounts.size(); i++) {
		if (fAccounts[i]->id == id)
			return fAccounts[i];
	}
	return AccountRef();
}


void
MainWindow::_LoadAccounts()
{
	BOnlineAccountRoster* const roster = BOnlineAccountRoster::Default();
	std::vector<AccountRef> accounts;
	for (int32 i = 0; i < roster->CountAccounts(); i++) {
		BOnlineAccount entry;
		if (roster->GetAccountAt(i, &entry) != B_OK
			|| strcmp(entry.Provider(), B_ONLINE_PROVIDER_MASTODON) != 0
			|| !entry.UsesService(B_ONLINE_SERVICE_SOCIAL)) {
			continue;
		}
		AccountRef account = _AccountFor(entry.ID());
		const bool isNew = account == NULL;
		if (isNew) {
			account = std::make_shared<Account>();
			account->id = entry.ID();
		}
		account->address = entry.Address();
		account->name = clean_line(entry.DisplayName(), 300);
		if (account->name.IsEmpty())
			account->name = account->address;
		const int32 at = account->address.FindLast('@');
		account->server = at >= 0 ? account->address.String() + at + 1 : "";
		accounts.push_back(account);
		if (isNew)
			_LoadAccount(account);
	}
	// what belongs to an account that is gone goes too
	for (size_t i = 0; i < fAccounts.size(); i++) {
		if (std::find(accounts.begin(), accounts.end(), fAccounts[i])
				!= accounts.end()) {
			continue;
		}
		const BString id(fAccounts[i]->id);
		fStreams.erase(id);
		fNewest.erase(id);
		const BString start = BString(id) << "/";
		for (std::map<BString, FeedRef>::iterator j = fPages.begin();
				j != fPages.end();) {
			if (j->first.StartsWith(start))
				j = fPages.erase(j);
			else
				++j;
		}
	}
	fAccounts = accounts;

	const bool there = !fAccounts.empty();
	fNewButton->SetEnabled(there);
	fCheckButton->SetEnabled(there);
	fSearch->SetEnabled(there);
	if (fAccount == NULL || _AccountFor(fAccount->id) == NULL) {
		_CloseSide();
		_ShowNote(NOTE_NONE);
		const AccountRef last = _AccountFor(fSaved.GetString("account", ""));
		fAccount = last != NULL ? last : there ? fAccounts[0] : AccountRef();
		fPage = NULL;
		_FillPlaces();
		if (fAccount != NULL)
			_GoTo(fAccount, "home");
		else {
			fList->SetRows(std::vector<RowRef>(), "");
			fList->SetState(false, B_TRANSLATE("Use your Mastodon account"),
				word("login"));
			show_view(fHeader, false);
			show_view(fNewItems, false);
		}
	} else
		_FillPlaces();
	_ShowStatus();
}


void
MainWindow::_LoadAccount(const AccountRef& account)
{
	const Account before(*account);
	fActions.Do([this, account, before](int32* cancelled) -> Finish {
		Account after(before);
		const Answer answer = load_account(&after, cancelled);
		return [this, account, after, answer] {
			_CheckAnswer(account, answer);
			if (!answer.IsOk())
				return;
			const BString readUpTo(account->readUpTo);
			const int32 unread = account->unread;
			const int32 unreadMessages = account->unreadMessages;
			const bool streams = account->streams;
			*account = after;
			if (compare_ids(readUpTo, account->readUpTo) > 0)
				account->readUpTo = readUpTo;
			account->unread = unread;
			account->unreadMessages = unreadMessages;
			account->streams = streams;
			account->signedOut = false;
			if (!account->me->name.IsEmpty())
				account->name = account->me->name;
			_FillPlaces();
			_ShowReplyBar();
			_CheckNotifications(account);
			_CheckMessages(account);
			_StartStream(account);
			if (fPage != NULL && fPage->account == account
				&& !fPage->loaded) {
				_Load(fPage, false);
			}
		};
	});
}


void
MainWindow::_FillPlaces()
{
	std::map<BString, bool> open;
	for (int32 i = 0; i < fPlaces->FullListCountItems(); i++) {
		const BSourceListItem* const item = static_cast<BSourceListItem*>(
			fPlaces->FullListItemAt(i));
		if (item->Kind() == B_SOURCE_LIST_GROUP)
			open[item->Id()] = item->IsExpanded();
	}
	std::vector<BListItem*> old;
	for (int32 i = 0; i < fPlaces->FullListCountItems(); i++)
		old.push_back(fPlaces->FullListItemAt(i));
	fPlaces->SetSelectionMessage(NULL);
	fPlaces->MakeEmpty();
	for (size_t i = 0; i < old.size(); i++)
		delete old[i];

	const float side = fPlaces->IconSize();
	for (size_t i = 0; i < fAccounts.size(); i++) {
		const Account& account = *fAccounts[i];
		BSourceListItem* const group = new BSourceListItem(account.name,
			account.id, NULL, B_SOURCE_LIST_GROUP);
		fPlaces->AddItem(group);
		std::vector<BSourceListItem*> rows;
		const BString start = BString(account.id) << "/";
		for (size_t j = 0; j < B_COUNT_OF(kPlaces); j++) {
			rows.push_back(new BSourceListItem(word(kPlaces[j].label),
				BString(start) << kPlaces[j].place,
				icon(kPlaces[j].icon, side)));
		}
		if (!account.feeds.empty()) {
			rows.push_back(new BSourceListItem(word("custom"),
				BString(start) << "custom", NULL, B_SOURCE_LIST_HEADING));
		}
		for (size_t j = 0; j < account.feeds.size(); j++) {
			rows.push_back(new BSourceListItem(account.feeds[j].name,
				BString(start) << "feed/" << account.feeds[j].id,
				icon(ICON_LIST, side)));
		}
		if (!account.tags.empty()) {
			rows.push_back(new BSourceListItem(word("tags"),
				BString(start) << "tags", NULL, B_SOURCE_LIST_HEADING));
		}
		for (size_t j = 0; j < account.tags.size(); j++) {
			rows.push_back(new BSourceListItem(BString("#")
				<< account.tags[j], BString(start) << "tag/"
				<< account.tags[j], icon(ICON_TAG, side)));
		}
		// AddUnder() puts an item right under the group
		for (size_t j = rows.size(); j-- > 0;)
			fPlaces->AddUnder(rows[j], group);
		const std::map<BString, bool>::const_iterator was
			= open.find(account.id);
		if (was != open.end() ? !was->second : fAccounts[i] != fAccount)
			fPlaces->Collapse(group);
	}
	fPlaces->SetSelectionMessage(new BMessage(kMsgPlace));
	_ShowCounts();
	if (fPage != NULL && fPage->account != NULL) {
		const BString id = BString(fPage->account->id) << "/" << fPage->place;
		if (fPlaces->ItemForId(id) != NULL) {
			fPlaces->SetSelectionMessage(NULL);
			fPlaces->SelectId(id);
			fPlaces->SetSelectionMessage(new BMessage(kMsgPlace));
		}
	}
}


void
MainWindow::_ShowCounts()
{
	const auto set = [this](const BString& id, int32 count) {
		BSourceListItem* const item = fPlaces->ItemForId(id);
		if (item == NULL)
			return;
		const int32 shown = count > 0 ? count : -1;
		if (item->Count() != shown) {
			item->SetCount(shown);
			fPlaces->Invalidate();
		}
	};
	for (size_t i = 0; i < fAccounts.size(); i++) {
		const Account& account = *fAccounts[i];
		set(BString(account.id) << "/notifications", account.unread);
		set(BString(account.id) << "/messages", account.unreadMessages);
		set(account.id, fAccounts[i] == fAccount ? 0
			: account.unread + account.unreadMessages);
	}
	_ShowStatus();
}


void
MainWindow::_SignOut(const BString& account)
{
	fActions.Do([account](int32* cancelled) -> Finish {
		r5_online_sign_out(account);
		// the roster tells that it is gone
		return Finish();
	});
}


// #pragma mark - places


static bool
has_new_posts(const BString& place)
{
	return place == "home" || place == "public" || place.StartsWith("tag/")
		|| place.StartsWith("feed/");
}


MainWindow::FeedRef
MainWindow::_PageFor(const AccountRef& account, const BString& place)
{
	const BString name = BString(account->id) << "/" << place;
	FeedRef& page = fPages[name];
	if (page == NULL) {
		page = std::make_shared<Feed>();
		page->account = account;
		page->place = place;
		if (place == "notifications")
			page->kind = PAGE_NOTIFICATIONS;
		else if (place == "messages")
			page->kind = PAGE_CONVERSATIONS;
	}
	return page;
}


void
MainWindow::_KeepPlace()
{
	if (fPage != NULL)
		fPage->offset = fList->Bounds().top;
	if (!fSide.empty())
		fSide.back()->offset = fSideList->Bounds().top;
}


void
MainWindow::_GoTo(const AccountRef& account, const char* place)
{
	if (account == NULL)
		return;
	const FeedRef page = _PageFor(account, place);
	if (page == fPage) {
		fList->ScrollToTop();
		return;
	}
	_KeepPlace();
	const bool other = fAccount != account;
	fAccount = account;
	fPage = page;
	fSaved.RemoveName("account");
	fSaved.AddString("account", account->id);
	fPlaces->SetSelectionMessage(NULL);
	if (!fPlaces->SelectId(BString(account->id) << "/" << place))
		fPlaces->DeselectAll();
	fPlaces->SetSelectionMessage(new BMessage(kMsgPlace));
	if (other) {
		_ShowNote(account->signedOut ? NOTE_SIGN_IN : NOTE_NONE);
		_ShowCounts();
	} else if (fNoteKind == NOTE_ERROR)
		_ShowNote(NOTE_NONE);
	_ShowHeader();
	_ShowPage(page, true);
	if (page->loaded && has_new_posts(page->place))
		_Refresh(page, false);
	else
		_Load(page, false);
	if (page->place == "notifications")
		_MarkNotificationsRead();
	_ShowStatus();
}


void
MainWindow::_ShowHeader()
{
	const bool notifications = fPage->place == "notifications";
	const bool isPublic = fPage->place == "public";
	show_view(fNotifyTabs, notifications);
	show_view(fPublicTabs, isPublic);
	show_view(fHeader, notifications || isPublic);
	if (notifications)
		fNotifyTabs->SetValue(fPage->tab);
	if (isPublic)
		fPublicTabs->SetValue(fPage->tab);
}


BString
MainWindow::_PathFor(const Feed& page) const
{
	const BString& place = page.place;
	BString path;
	if (place == "home")
		path = "/api/v1/timelines/home?limit=40";
	else if (place == "messages")
		path = "/api/v1/conversations?limit=40";
	else if (place == "public") {
		path = "/api/v1/timelines/public?limit=40";
		path << (page.tab == 1 ? "&local=true" : page.tab == 2
			? "&remote=true" : "");
	} else if (place == "saved")
		path = "/api/v1/bookmarks?limit=40";
	else if (place == "liked")
		path = "/api/v1/favourites?limit=40";
	else if (place.StartsWith("feed/")) {
		path = "/api/v1/timelines/list/";
		path << place.String() + 5 << "?limit=40";
	} else if (place.StartsWith("tag/")) {
		path = "/api/v1/timelines/tag/";
		path << encode_address_part(place.String() + 4) << "?limit=40";
	} else if (place == "account" || place.StartsWith("person/")) {
		const BString id(place == "account" ? page.account->me != NULL
			? page.account->me->id : BString()
			: BString(place.String() + 7));
		path = "/api/v1/accounts/";
		path << id << "/statuses?limit=40" << (page.tab == 1
			? "&only_media=true" : page.tab == 2 ? "&pinned=true" : "");
	}
	return path;
}


RowRef
MainWindow::_PostRow(const PostRef& post) const
{
	const RowRef row = std::make_shared<Row>();
	row->kind = ROW_POST;
	row->id << "post/" << post->timelineId;
	row->post = post;
	row->showText = fSettings.showWarned;
	row->showMedia = fSettings.showMedia;
	return row;
}


static BString
first_text(const PostRef& post)
{
	if (post == NULL)
		return "";
	if (!post->warning.IsEmpty())
		return post->warning;
	BString text(post->text.text);
	text.Truncate(400);
	return clean_line(text, 400);
}


static RowRef
person_row(const PersonRef& person)
{
	const RowRef row = std::make_shared<Row>();
	row->kind = ROW_LINE;
	row->id << "person/" << person->id;
	row->person = person;
	row->title = person->name;
	row->detail << '@' << person->address;
	return row;
}


static RowRef
heading_row(const char* title)
{
	const RowRef row = std::make_shared<Row>();
	row->kind = ROW_HEADING;
	row->id << "heading/" << title;
	row->title = word(title);
	return row;
}


static RowRef
tag_row(const BString& tag)
{
	const RowRef row = std::make_shared<Row>();
	row->kind = ROW_TAG;
	row->id << "tag/" << tag;
	row->title << '#' << tag;
	return row;
}


// What happened, in one line, and the icon that goes with it.
static BString
describe(const Notification& notification, const Account& account,
	icon_id* _icon)
{
	const BString name(notification.people[0]->name);
	const auto sentence = [&](const char* one, const char* many) {
		return notification.count > 1 && many != NULL
			? word_count(many, notification.count - 1, "name", name)
			: word_with(one, "name", name);
	};
	switch (notification.kind) {
		case NOTIFY_LIKE:
			*_icon = ICON_STAR;
			return sentence("didLike", "didLikeMany");
		case NOTIFY_BOOST:
			*_icon = ICON_BOOST;
			return sentence("didBoost", "didBoostMany");
		case NOTIFY_FOLLOW:
			*_icon = ICON_PEOPLE;
			return sentence("didFollow", "didFollowMany");
		case NOTIFY_REQUEST:
			*_icon = ICON_PEOPLE;
			return sentence("wantsFollow", NULL);
		case NOTIFY_POLL:
			*_icon = ICON_POLL;
			return word(account.me != NULL && notification.people[0]->id
				== account.me->id ? "ownPollEnded" : "pollEnded");
		case NOTIFY_POST:
			*_icon = ICON_NEW_POST;
			return sentence("didPost", NULL);
		case NOTIFY_UPDATE:
			*_icon = ICON_NEW_POST;
			return sentence("didUpdate", NULL);
		case NOTIFY_QUOTE:
			*_icon = ICON_REPLY;
			return sentence("isQuote", NULL);
		case NOTIFY_MENTION:
			break;
	}
	BString text(name);
	text << " \xc2\xb7 ";
	const Post& post = *notification.post;
	if (post.visibility == VISIBLE_DIRECT) {
		*_icon = ICON_MAIL;
		return text << word("isMessage");
	}
	*_icon = ICON_REPLY;
	return text << word(account.me != NULL
		&& post.replyToPerson == account.me->id ? "isReply" : "isMention");
}


std::vector<RowRef>
MainWindow::_RowsOf(const Feed& page, const Page& loaded) const
{
	const Account& account = *page.account;
	std::vector<RowRef> rows;
	for (size_t i = 0; i < loaded.posts.size(); i++)
		rows.push_back(_PostRow(loaded.posts[i]));
	for (size_t i = 0; i < loaded.notifications.size(); i++) {
		const Notification& notification = loaded.notifications[i];
		const RowRef row = std::make_shared<Row>();
		row->kind = ROW_LINE;
		row->id << "notification/" << notification.key;
		row->notification = notification;
		row->person = notification.people[0];
		row->title = describe(notification, account, &row->icon);
		row->detail = notification.post != NULL
			? first_text(notification.post)
			: BString("@") << row->person->address;
		row->when = notification.created;
		row->unread = compare_ids(notification.newest, account.readUpTo) > 0;
		rows.push_back(row);
	}
	for (size_t i = 0; i < loaded.conversations.size(); i++) {
		const Conversation& conversation = loaded.conversations[i];
		const RowRef row = std::make_shared<Row>();
		row->kind = ROW_LINE;
		row->id << "conversation/" << conversation.id;
		row->conversation = conversation.id;
		row->person = !conversation.people.empty() ? conversation.people[0]
			: conversation.last->author;
		for (size_t j = 0; j < conversation.people.size() && j < 10; j++) {
			if (j > 0)
				row->title << ", ";
			row->title << conversation.people[j]->name;
		}
		if (row->title.IsEmpty())
			row->title = row->person->name;
		row->detail = first_text(conversation.last);
		row->notification.post = conversation.last;
		row->when = conversation.last->created;
		row->icon = ICON_MAIL;
		row->unread = conversation.unread;
		rows.push_back(row);
	}
	return rows;
}


// Under or over what is there, and nothing twice.
void
MainWindow::_Merge(const FeedRef& page, const Page& loaded, bool more)
{
	const std::vector<RowRef> rows = _RowsOf(*page, loaded);
	std::set<BString> ids;
	std::vector<RowRef> all;
	const auto add = [&](const std::vector<RowRef>& from) {
		for (size_t i = 0; i < from.size(); i++) {
			if (ids.insert(from[i]->id).second)
				all.push_back(from[i]);
		}
	};
	if (more) {
		add(page->rows);
		add(rows);
		page->older = loaded.answer.older;
	} else if (page->kind == PAGE_POSTS || !page->loaded || rows.empty()) {
		// a profile keeps its first row
		if (!page->rows.empty() && page->rows[0]->kind == ROW_PROFILE)
			all.push_back(page->rows[0]);
		add(rows);
		page->older = loaded.answer.older;
	} else {
		// the first page again, and what was loaded under it
		add(rows);
		const size_t count = all.size();
		const BString last(rows.back()->notification.newest);
		std::vector<RowRef> old;
		for (size_t i = 0; i < page->rows.size(); i++) {
			const RowRef& row = page->rows[i];
			if (page->kind != PAGE_NOTIFICATIONS
				|| compare_ids(row->notification.newest, last) < 0) {
				old.push_back(row);
			}
		}
		if (!loaded.answer.older.IsEmpty())
			add(old);
		if (all.size() == count)
			page->older = loaded.answer.older;
	}
	page->rows = all;
}


bool
MainWindow::_Loaded(const FeedRef& page, int32 load, const Answer& answer)
{
	if (page->load != load)
		return false;
	page->loading = false;
	page->failed = !answer.IsOk();
	_CheckAnswer(page->account, answer);
	return true;
}


void
MainWindow::_Load(const FeedRef& page, bool more)
{
	if (page->loading || (more && page->older.IsEmpty()))
		return;
	const bool person = page->place == "account"
		|| page->place.StartsWith("person/");
	if (page->account->me == NULL && page->place == "account") {
		// _LoadAccount() comes back for it
		_ShowPage(page);
		return;
	}
	if (page->place == "explore")
		return _LoadExplore(page);
	if (page->place.StartsWith("search/"))
		return _LoadSearch(page);
	if (page->place.StartsWith("thread/"))
		return _LoadThread(page);
	if (person && !more)
		return _LoadPerson(page);
	page->loading = true;
	const int32 load = ++page->load;
	_ShowPage(page);
	const BString account(page->account->id);
	const page_kind kind = page->kind;
	const bool mentions = page->tab == 1;
	const BString older(more ? page->older : BString());
	BString path(_PathFor(*page));
	if (more)
		path << "&max_id=" << older;
	fCourier.Do([=](int32* cancelled) -> Finish {
		const Page loaded = kind == PAGE_NOTIFICATIONS
			? load_notifications(account, mentions, older, cancelled)
			: load_page(account, path, kind, cancelled);
		return [=] {
			if (!_Loaded(page, load, loaded.answer))
				return;
			if (loaded.answer.IsOk()) {
				_Merge(page, loaded, more);
				page->loaded = true;
				if (!more) {
					page->fresh.clear();
					page->freshCut = false;
				}
			}
			_ShowPage(page);
		};
	});
}


void
MainWindow::_LoadExplore(const FeedRef& page)
{
	page->loading = true;
	const int32 load = ++page->load;
	_ShowPage(page);
	const BString account(page->account->id);
	fCourier.Do([=](int32* cancelled) -> Finish {
		const Page posts = load_page(account,
			"/api/v1/trends/statuses?limit=20", PAGE_POSTS, cancelled);
		const Page tags = load_page(account, "/api/v1/trends/tags?limit=5",
			PAGE_TAGS, cancelled);
		const Page people = load_page(account,
			"/api/v2/suggestions?limit=5", PAGE_PEOPLE, cancelled);
		return [=] {
			// a server may have one of them turned off
			if (!_Loaded(page, load, posts.answer.IsOk() ? posts.answer
					: tags.answer)) {
				return;
			}
			if (!page->failed) {
				page->loaded = true;
				page->rows.clear();
				if (!tags.tags.empty())
					page->rows.push_back(heading_row("trendingTags"));
				for (size_t i = 0; i < tags.tags.size(); i++)
					page->rows.push_back(tag_row(tags.tags[i]));
				if (!people.people.empty())
					page->rows.push_back(heading_row("whoToFollow"));
				for (size_t i = 0; i < people.people.size(); i++)
					page->rows.push_back(person_row(people.people[i]));
				if (!posts.posts.empty())
					page->rows.push_back(heading_row("trendingPosts"));
				for (size_t i = 0; i < posts.posts.size(); i++)
					page->rows.push_back(_PostRow(posts.posts[i]));
			}
			_ShowPage(page);
		};
	});
}


void
MainWindow::_LoadSearch(const FeedRef& page)
{
	page->loading = true;
	const int32 load = ++page->load;
	_ShowPage(page);
	const BString account(page->account->id);
	const BString text(page->place.String() + 7);
	fCourier.Do([=](int32* cancelled) -> Finish {
		const Found found = search(account, text, cancelled);
		return [=] {
			if (!_Loaded(page, load, found.answer))
				return;
			if (!page->failed) {
				page->loaded = true;
				page->rows.clear();
				if (!found.people.empty())
					page->rows.push_back(heading_row("people"));
				for (size_t i = 0; i < found.people.size(); i++)
					page->rows.push_back(person_row(found.people[i]));
				if (!found.tags.empty())
					page->rows.push_back(heading_row("tags"));
				for (size_t i = 0; i < found.tags.size(); i++)
					page->rows.push_back(tag_row(found.tags[i]));
				if (!found.posts.empty())
					page->rows.push_back(heading_row("posts"));
				for (size_t i = 0; i < found.posts.size(); i++)
					page->rows.push_back(_PostRow(found.posts[i]));
				// somebody pasted a link: this is what it was about
				if (is_web_address(text) && page == fPage) {
					if (found.posts.size() == 1)
						_OpenThread(page->account, found.posts[0]);
					else if (found.posts.empty() && found.people.size() == 1)
						_OpenPerson(page->account, found.people[0]);
				}
			}
			_ShowPage(page);
		};
	});
}


void
MainWindow::_LoadPerson(const FeedRef& page)
{
	const bool own = page->place == "account" || (page->account->me != NULL
		&& page->place == (BString("person/") << page->account->me->id));
	const BString id(page->place == "account" ? page->account->me->id
		: BString(page->place.String() + 7));
	page->loading = true;
	const int32 load = ++page->load;
	_ShowPage(page);
	const BString account(page->account->id);
	const BString path(_PathFor(*page));
	fCourier.Do([=](int32* cancelled) -> Finish {
		const Profile profile = load_profile(account, id, own, cancelled);
		Page posts;
		if (profile.answer.IsOk())
			posts = load_page(account, path, PAGE_POSTS, cancelled);
		return [=] {
			if (!_Loaded(page, load, profile.answer))
				return;
			if (!page->failed) {
				const RowRef row = std::make_shared<Row>();
				row->kind = ROW_PROFILE;
				row->id = "profile";
				row->person = profile.person;
				row->relation = profile.relation;
				row->own = own;
				row->tab = page->tab;
				page->rows.assign(1, row);
				_Merge(page, posts, false);
				page->loaded = true;
				page->failed = !posts.answer.IsOk();
			}
			_ShowPage(page);
		};
	});
}


void
MainWindow::_LoadThread(const FeedRef& page)
{
	if (!page->place.StartsWith("thread/"))
		return;
	page->loading = true;
	const int32 load = ++page->load;
	_ShowPage(page);
	const BString account(page->account->id);
	const BString id(page->about->id);
	fCourier.Do([=](int32* cancelled) -> Finish {
		const ::Thread thread = load_thread(account, id, cancelled);
		return [=] {
			if (!_Loaded(page, load, thread.answer))
				return;
			if (thread.answer.IsOk()) {
				_ReplacePost(page->account, thread.post);
				page->about = thread.post;
				// what was opened or chosen in the rows stays
				const std::vector<RowRef> before(page->rows);
				page->rows.clear();
				const auto add = [&](const PostRef& post, bool chosen) {
					RowRef row = _PostRow(post);
					for (size_t i = 0; i < before.size(); i++) {
						if (before[i]->id == row->id) {
							row = std::make_shared<Row>(*before[i]);
							row->post = post;
						}
					}
					row->chosen = chosen;
					row->thread = false;
					if (!page->rows.empty() && post->replyTo
							== page->rows.back()->post->id) {
						page->rows.back()->thread = true;
					}
					page->rows.push_back(row);
				};
				for (size_t i = 0; i < thread.before.size(); i++)
					add(thread.before[i], false);
				add(thread.post, true);
				const RowRef chosen(page->rows.back());
				for (size_t i = 0; i < thread.after.size(); i++)
					add(thread.after[i], false);
				chosen->thread = false;
				const bool first = !page->loaded;
				page->loaded = true;
				_ShowPage(page);
				if (first && !thread.before.empty() && !fSide.empty()
					&& fSide.back() == page) {
					fSideList->ScrollToRow(chosen);
				}
				return;
			}
			_ShowPage(page);
		};
	});
}


std::vector<RowRef>
MainWindow::_Visible(const Feed& page) const
{
	if (page.place != "home" || (fSettings.showBoosts
			&& fSettings.showReplies)) {
		return page.rows;
	}
	std::vector<RowRef> rows;
	for (size_t i = 0; i < page.rows.size(); i++) {
		const Post& post = *page.rows[i]->post;
		const bool boost = post.booster != NULL;
		const bool reply = !boost && !post.replyTo.IsEmpty()
			&& post.replyToPerson != post.author->id;
		if ((!boost || fSettings.showBoosts)
			&& (!reply || fSettings.showReplies)) {
			rows.push_back(page.rows[i]);
		}
	}
	return rows;
}


void
MainWindow::_ShowPage(const FeedRef& page, bool opened)
{
	PostList* const list = page == fPage ? fList
		: !fSide.empty() && page == fSide.back() ? fSideList : NULL;
	if (list == NULL)
		return;
	const BString selected(page->selected);
	const std::vector<RowRef> rows = _Visible(*page);
	if (opened)
		list->SetRows(std::vector<RowRef>(), page->account->serverAddress);
	list->SetRows(rows, page->account->serverAddress);
	for (size_t i = 0; i < rows.size() && opened; i++) {
		if (rows[i]->id == selected)
			list->Select(rows[i], false);
	}
	_ShowState(list, page);
	if (opened)
		list->ScrollTo(BPoint(0, page->offset));
	if (list == fList) {
		const bool fresh = !page->fresh.empty();
		if (fresh)
			fNewItems->SetCount(page->fresh.size());
		show_view(fNewItems, fresh);
	}
}


void
MainWindow::_ShowState(PostList* list, const FeedRef& page)
{
	const bool empty = page->rows.empty() || (page->rows.size() == 1
		&& page->rows[0]->kind == ROW_PROFILE);
	if (page->loading) {
		// a refresh of what is there is silent
		const bool show = empty || !page->loaded || !page->older.IsEmpty();
		list->SetState(show, show ? word("loading") : NULL);
		return;
	}
	if (page->failed) {
		list->SetState(false, page->account->signedOut
			? B_TRANSLATE("You have to sign in again.")
			: word("networkError"), page->account->signedOut
			? word("login") : word("retry"));
		return;
	}
	if (!empty || !page->loaded) {
		list->SetState(false, NULL);
		return;
	}
	const char* text = "noPosts";
	const char* button = NULL;
	if (page->place == "home") {
		text = "noHome";
		button = word("whoToFollow");
	} else if (page->place == "messages")
		text = "noMessages";
	else if (page->place == "notifications")
		text = "noNotifications";
	else if (page->place == "explore")
		text = "noExplore";
	else if (page->place == "public")
		text = "noPublic";
	else if (page->place == "saved")
		text = "noSaved";
	else if (page->place == "liked")
		text = "noLiked";
	else if (page->place.StartsWith("tag/"))
		text = "noTag";
	else if (page->place.StartsWith("feed/"))
		text = "noFeed";
	else if (page->place.StartsWith("search/"))
		text = "noResults";
	else if (page->tab == 2)
		text = "noFeatured";
	list->SetState(false, word(text), button);
}


// "asked": somebody wants to see them now. Otherwise they wait above the list.
void
MainWindow::_Refresh(const FeedRef& page, bool asked)
{
	if (page->loading)
		return;
	if (!page->loaded || !has_new_posts(page->place) || page->rows.empty()) {
		if (asked || !page->loaded || has_new_posts(page->place))
			_Load(page, false);
		return;
	}
	const BString busy = BString(page->account->id) << "/new/" << page->place;
	if (!fBusy.insert(busy).second) {
		if (asked)
			fBusy.insert(BString(busy) << "!");
		return;
	}
	if (asked)
		fBusy.insert(BString(busy) << "!");
	const BString account(page->account->id);
	const BString path(_PathFor(*page));
	const BString newest(!page->fresh.empty()
		? page->fresh[0]->post->timelineId
		: page->rows[0]->post->timelineId);
	const int32 load = page->load;
	fCourier.Do([=](int32* cancelled) -> Finish {
		const Page loaded = load_newer(account, path, PAGE_POSTS, newest,
			cancelled);
		return [=] {
			fBusy.erase(busy);
			const bool show = fBusy.erase(BString(busy) << "!") > 0;
			_CheckAnswer(page->account, loaded.answer);
			if (page->load != load)
				return;
			if (loaded.answer.IsOk()) {
				std::vector<RowRef> rows = _RowsOf(*page, loaded);
				std::set<BString> ids;
				for (size_t i = 0; i < rows.size(); i++)
					ids.insert(rows[i]->id);
				for (size_t i = 0; i < page->fresh.size(); i++) {
					if (ids.insert(page->fresh[i]->id).second)
						rows.push_back(page->fresh[i]);
				}
				page->freshCut |= cut_list(&rows, kMostRows);
				page->fresh = rows;
			}
			if (show && page == fPage)
				_ShowFresh();
			else
				_ShowPage(page);
		};
	});
}


void
MainWindow::_ShowFresh()
{
	if (fPage == NULL)
		return;
	if (!fPage->fresh.empty()) {
		std::vector<RowRef> rows(fPage->fresh);
		std::set<BString> ids;
		for (size_t i = 0; i < rows.size(); i++)
			ids.insert(rows[i]->id);
		for (size_t i = 0; i < fPage->rows.size() && !fPage->freshCut; i++) {
			if (ids.insert(fPage->rows[i]->id).second)
				rows.push_back(fPage->rows[i]);
		}
		// what is cut off can be loaded again
		if (cut_list(&rows, kMostRows) || fPage->freshCut)
			fPage->older = rows.back()->post->timelineId;
		fPage->rows = rows;
		fPage->fresh.clear();
		fPage->freshCut = false;
	}
	_ShowPage(fPage);
	fList->ScrollToTop();
}


// #pragma mark - the side


void
MainWindow::_ShowSide(bool show)
{
	if (fSideItem->IsVisible() == show)
		return;
	fCloseSide->SetEnabled(show);
	if (show) {
		const float wanted = px(452);
		const float center = fCenter->Bounds().Width() + 1;
		const BRect screen = BScreen(this).Frame();
		const bool room = Frame().right + wanted <= screen.right;
		const float width = Frame().Width();
		fColumns->SetItemWeight(2, center);
		fColumns->SetItemWeight(3, room ? wanted : center);
		// wide enough first, or the limits of the window resize it too
		if (room)
			ResizeTo(width + wanted, Frame().Height());
		fSideItem->SetVisible(true);
		UpdateSizeLimits();
		Layout(false);
		fGrown = std::max(Frame().Width() - width, 0.0f);
		if (!room)
			MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
	} else {
		fSideItem->SetVisible(false);
		UpdateSizeLimits();
		Layout(false);
		if (fGrown > 0)
			ResizeTo(Frame().Width() - fGrown, Frame().Height());
		fGrown = 0;
		fList->MakeFocus(true);
	}
}


void
MainWindow::_OpenSide(const FeedRef& page)
{
	if (!fSide.empty() && fSide.back() == page) {
		_Load(page, false);
		return;
	}
	_KeepPlace();
	fSide.push_back(page);
	if (fSide.size() > 50)
		fSide.erase(fSide.begin());
	_ShowSide(true);
	fSideTitle->SetText(page->title);
	show_view(fBackButton, fSide.size() > 1);
	_ShowReplyBar();
	page->offset = 0;
	_ShowPage(page, true);
	_Load(page, false);
}


void
MainWindow::_CloseSide()
{
	if (fSide.empty())
		return;
	_KeepPlace();
	fSide.clear();
	_ShowSide(false);
}


void
MainWindow::_Back()
{
	if (fSide.size() < 2)
		return;
	fSide.pop_back();
	const FeedRef page = fSide.back();
	fSideTitle->SetText(page->title);
	show_view(fBackButton, fSide.size() > 1);
	_ShowReplyBar();
	_ShowPage(page, true);
}


void
MainWindow::_ShowReplyBar()
{
	const bool show = !fSide.empty()
		&& fSide.back()->place.StartsWith("thread/")
		&& fSide.back()->account->me != NULL;
	if (show) {
		fReply->SetAccount(fSide.back()->account);
		fReply->SetReply(fSide.back()->about);
	}
	show_view(fReplyBar, show);
}


void
MainWindow::_OpenThread(const AccountRef& account, const PostRef& post,
	bool reply)
{
	// of its own: the side is about this post, also when a list is loaded
	// again
	const FeedRef page = !fSide.empty() && fSide.back()->account == account
			&& fSide.back()->place == (BString("thread/") << post->id)
		? fSide.back() : std::make_shared<Feed>();
	if (page->place.IsEmpty()) {
		page->account = account;
		page->place << "thread/" << post->id;
		page->title = word_with("postBy", "name", post->author->name);
		page->about = std::make_shared<Post>(*post);
		page->about->booster = NULL;
		page->about->timelineId = post->id;
		const RowRef row = _PostRow(page->about);
		row->chosen = true;
		page->rows.push_back(row);
	}
	_OpenSide(page);
	if (reply && !fReplyBar->IsHidden(fReplyBar))
		fReply->Expand();
}


void
MainWindow::_OpenPerson(const AccountRef& account, const PersonRef& person)
{
	_OpenPersonID(account, person->id, person->name);
}


void
MainWindow::_OpenPersonID(const AccountRef& account, const BString& id,
	const BString& name)
{
	const BString place = BString("person/") << id;
	FeedRef page;
	if (!fSide.empty() && fSide.back()->account == account
		&& fSide.back()->place == place) {
		page = fSide.back();
	} else {
		page = std::make_shared<Feed>();
		page->account = account;
		page->place = place;
		page->title = name;
	}
	_OpenSide(page);
}


void
MainWindow::_OpenTag(const AccountRef& account, const BString& tag)
{
	if (tag.IsEmpty())
		return;
	const FeedRef page = std::make_shared<Feed>();
	page->account = account;
	page->place << "tag/" << tag;
	page->title << '#' << tag;
	_OpenSide(page);
}


// #pragma mark - by itself


void
MainWindow::_CheckAll(bool asked)
{
	for (size_t i = 0; i < fAccounts.size(); i++) {
		const AccountRef& account = fAccounts[i];
		if (account->signedOut && !asked)
			continue;
		if (!account->loaded) {
			_LoadAccount(account);
			continue;
		}
		if (!asked && account->streams && fTicks % kStreamTicks != 0)
			continue;
		_CheckNotifications(account);
		_CheckMessages(account);
		const FeedRef home = _PageFor(account, "home");
		if (home->loaded && home != fPage)
			_Refresh(home, false);
	}
	if (fPage != NULL && (asked || (has_new_posts(fPage->place)
			&& (!fPage->account->streams || fPage->place != "home"
				|| fTicks % kStreamTicks == 0)))) {
		_Refresh(fPage, asked);
	}
}


void
MainWindow::_CheckNotifications(const AccountRef& account)
{
	const BString busy = BString(account->id) << "/notifications";
	if (!fBusy.insert(busy).second)
		return;
	const BString id(account->id);
	fCourier.Do([=](int32* cancelled) -> Finish {
		const Page loaded = load_notifications(id, false, "", cancelled);
		return [=] {
			fBusy.erase(busy);
			_CheckAnswer(account, loaded.answer);
			if (!loaded.answer.IsOk() || _AccountFor(id) != account)
				return;
			const bool first = fNewest.find(id) == fNewest.end();
			const BString before(first ? BString() : fNewest[id]);
			BString newest(before);
			account->unread = 0;
			for (size_t i = loaded.notifications.size(); i-- > 0;) {
				const Notification& one = loaded.notifications[i];
				if (compare_ids(one.newest, account->readUpTo) > 0)
					account->unread++;
				if (!first && compare_ids(one.newest, before) > 0)
					_Notify(account, one);
				if (compare_ids(one.newest, newest) > 0)
					newest = one.newest;
			}
			fNewest[id] = newest;
			const FeedRef page = _PageFor(account, "notifications");
			if (page->tab == 0 && !page->loading && page->loaded) {
				_Merge(page, loaded, false);
				_ShowPage(page);
			}
			if (page == fPage && IsActive())
				_MarkNotificationsRead();
			_ShowCounts();
		};
	});
}


void
MainWindow::_CheckMessages(const AccountRef& account)
{
	const BString busy = BString(account->id) << "/messages";
	if (!fBusy.insert(busy).second)
		return;
	const BString id(account->id);
	fCourier.Do([=](int32* cancelled) -> Finish {
		const Page loaded = load_page(id, "/api/v1/conversations?limit=40",
			PAGE_CONVERSATIONS, cancelled);
		return [=] {
			fBusy.erase(busy);
			_CheckAnswer(account, loaded.answer);
			if (!loaded.answer.IsOk())
				return;
			account->unreadMessages = 0;
			for (size_t i = 0; i < loaded.conversations.size(); i++) {
				if (loaded.conversations[i].unread)
					account->unreadMessages++;
			}
			const FeedRef page = _PageFor(account, "messages");
			if (!page->loading) {
				// also when nobody looked yet: "Mark all as read" needs them
				_Merge(page, loaded, false);
				page->loaded = true;
				_ShowPage(page);
			}
			_ShowCounts();
		};
	});
}


void
MainWindow::_Notify(const AccountRef& account,
	const Notification& notification)
{
	bool wanted = fSettings.notifyOther;
	switch (notification.kind) {
		case NOTIFY_MENTION:
		case NOTIFY_QUOTE:
			wanted = fSettings.notifyMentions;
			break;
		case NOTIFY_FOLLOW:
		case NOTIFY_REQUEST:
			wanted = fSettings.notifyFollows;
			break;
		case NOTIFY_BOOST:
			wanted = fSettings.notifyBoosts;
			break;
		case NOTIFY_LIKE:
			wanted = fSettings.notifyLikes;
			break;
		default:
			break;
	}
	if (!fSettings.notify || !wanted || (IsActive() && fPage != NULL
			&& fPage->place == "notifications"
			&& fPage->account == account)
		|| compare_ids(notification.newest, account->readUpTo) <= 0) {
		return;
	}
	icon_id kind = ICON_NONE;
	BNotification message(B_INFORMATION_NOTIFICATION);
	message.SetGroup(fAccounts.size() > 1 ? account->name
		: BString(kAppName));
	message.SetTitle(describe(notification, *account, &kind));
	message.SetContent(first_text(notification.post));
	message.SetMessageID(BString("postan-") << account->id << "-"
		<< notification.key);
	const BBitmap* const bitmap = icon(kind, 32);
	if (bitmap != NULL)
		message.SetIcon(bitmap);
	message.SetOnClickApp(kSignature);
	message.AddOnClickArg(BString("--notifications=") << account->id);
	message.Send();
}


void
MainWindow::_MarkNotificationsRead(bool send)
{
	const AccountRef account(fAccount);
	if (account == NULL)
		return;
	const std::map<BString, BString>::const_iterator newest
		= fNewest.find(account->id);
	if (newest == fNewest.end() || compare_ids(newest->second,
			account->readUpTo) <= 0) {
		return;
	}
	account->readUpTo = newest->second;
	account->unread = 0;
	_ShowCounts();
	BString path("/api/v1/markers?notifications%5Blast_read_id%5D=");
	path << account->readUpTo;
	const BString id(account->id);
	fActions.Do([id, path](int32* cancelled) -> Finish {
		change(id, "POST", path, cancelled);
		return Finish();
	});
}


void
MainWindow::_StartStream(const AccountRef& account)
{
	const BString id(account->id);
	std::shared_ptr<Stream>& stream = fStreams[id];
	if (stream != NULL)
		return;
	stream = std::make_shared<Stream>(this);
	const BMessenger window(this);
	stream->courier.Do([this, id, window](int32* cancelled) -> Finish {
		listen(id, [&](const char* event, const BString& about) {
			BMessage message(kMsgStream);
			message.AddString("account", id);
			message.AddString("event", event);
			message.AddString("id", about);
			window.SendMessage(&message);
		}, cancelled);
		return [this, id] {
			const AccountRef account = _AccountFor(id);
			if (account != NULL)
				account->streams = false;
		};
	});
}


void
MainWindow::_StreamEvent(BMessage* message)
{
	const BString id(message->GetString("account", ""));
	const BString event(message->GetString("event", ""));
	const AccountRef account = _AccountFor(id);
	if (account == NULL)
		return;
	if (event == "open" || event == "close") {
		account->streams = event == "open";
		if (account->streams) {
			_LookAt(id, "update");
			_LookAt(id, "notification");
		}
	} else if (event == "delete")
		_RemovePost(account, message->GetString("id", ""));
	else if (event == "status.update") {
		const BString post(message->GetString("id", ""));
		if (is_id(post) && _HasPost(account, post))
			_LoadPost(account, post);
	} else if (event == "update" || event == "notification"
		|| event == "conversation") {
		_LookAt(id, event);
	}
}


// In a moment: more of them may come at once.
void
MainWindow::_LookAt(const BString& account, const char* what)
{
	if (!fDue.insert(BString(account) << "/" << what).second)
		return;
	BMessage due(kMsgDue);
	due.AddString("account", account);
	due.AddString("event", what);
	BMessageRunner::StartSending(BMessenger(this), &due, kDueDelay, 1);
}


void
MainWindow::_CheckAnswer(const AccountRef& account, const Answer& answer)
{
	if (answer.status == B_CANCELED)
		return;
	const bool refused = answer.status == B_NOT_ALLOWED
		&& (answer.code == 0 || answer.code == 401);
	if (refused)
		account->signedOut = true;
	else if (answer.IsOk())
		account->signedOut = false;
	if (account != fAccount)
		return;
	if (answer.IsOk())
		fUpdated = time(NULL);
	if (refused)
		_ShowNote(NOTE_SIGN_IN);
	else if (answer.code == 0 && !answer.IsOk())
		_ShowNote(NOTE_OFFLINE);
	else if (fNoteKind == NOTE_OFFLINE || fNoteKind == NOTE_SIGN_IN)
		_ShowNote(NOTE_NONE);
	_ShowStatus();
}


void
MainWindow::_ShowNote(note note, const char* text)
{
	fNoteKind = note;
	switch (note) {
		case NOTE_NONE:
			break;
		case NOTE_OFFLINE:
			fNoteText->SetText(word("networkError"));
			fNoteButton->SetLabel(word("retry"));
			break;
		case NOTE_SIGN_IN:
			fNoteText->SetText(B_TRANSLATE("You have to sign in again."));
			fNoteButton->SetLabel(word("login"));
			break;
		case NOTE_ERROR:
			fNoteText->SetText(text);
			fNoteText->SetToolTip(text);
			fNoteButton->SetLabel(B_TRANSLATE("OK"));
			break;
	}
	show_view(fNote, note != NOTE_NONE);
	_ShowStatus();
}


void
MainWindow::_ShowStatus()
{
	if (fAccount == NULL) {
		fStatus->Set(0, "", "");
		return;
	}
	const bool offline = fNoteKind == NOTE_OFFLINE
		|| fNoteKind == NOTE_SIGN_IN;
	BString right;
	if (fPage != NULL && fPage->place == "notifications"
		&& fAccount->unread > 0) {
		BString number;
		number << fAccount->unread;
		right = B_TRANSLATE("%count% unread");
		right.ReplaceAll("%count%", number);
	} else if (fUpdated != 0) {
		BString at;
		BTimeFormat().Format(at, fUpdated, B_SHORT_TIME_FORMAT);
		right = B_TRANSLATE("Updated %time%");
		right.ReplaceAll("%time%", at);
	}
	fStatus->Set(offline ? 2 : 1, offline ? B_TRANSLATE("Not connected")
		: fAccount->server.String(), right);
}


// #pragma mark - posts and people


MainWindow::Target
MainWindow::_TargetOf(PostList* list, const RowRef& row) const
{
	Target target;
	target.list = list;
	const FeedRef page = list == fList ? fPage
		: fSide.empty() ? FeedRef() : fSide.back();
	if (page == NULL || row == NULL)
		return target;
	target.row = row;
	target.account = page->account;
	target.post = row->kind == ROW_POST ? row->post
		: row->kind == ROW_LINE ? row->notification.post : PostRef();
	target.person = target.post != NULL ? target.post->author : row->person;
	return target;
}


// What the menu and the shortcuts are about.
MainWindow::Target
MainWindow::_Target() const
{
	const bool side = !fSide.empty() && CurrentFocus() != fList;
	PostList* const list = side ? fSideList : fList;
	RowRef row = list->Selection();
	if (row == NULL && side) {
		const std::vector<RowRef>& rows = list->Rows();
		for (size_t i = 0; i < rows.size(); i++) {
			if (rows[i]->chosen)
				row = rows[i];
		}
	}
	return _TargetOf(list, row);
}


void
MainWindow::_ForEachPost(const AccountRef& account, const BString& id,
	const std::function<void(Post& post, bool quoted)>& change)
{
	std::set<Post*> done;
	const auto each = [&](const FeedRef& page) {
		if (page == NULL || page->account != account)
			return;
		const auto look = [&](const PostRef& post) {
			if (post == NULL)
				return;
			if (post->id == id && done.insert(post.get()).second)
				change(*post, false);
			const PostRef quote(post->quote);
			if (quote != NULL && quote->id == id
				&& done.insert(quote.get()).second) {
				change(*quote, true);
			}
		};
		for (size_t i = 0; i < page->rows.size(); i++) {
			look(page->rows[i]->post);
			look(page->rows[i]->notification.post);
		}
		for (size_t i = 0; i < page->fresh.size(); i++)
			look(page->fresh[i]->post);
		look(page->about);
	};
	for (std::map<BString, FeedRef>::iterator i = fPages.begin();
			i != fPages.end(); ++i) {
		each(i->second);
	}
	for (size_t i = 0; i < fSide.size(); i++)
		each(fSide[i]);
	fList->PostsChanged();
	fSideList->PostsChanged();
}


void
MainWindow::_ReplacePost(const AccountRef& account, const PostRef& post)
{
	if (post == NULL)
		return;
	const Post fresh(*post);
	_ForEachPost(account, post->id, [&](Post& old, bool quoted) {
		Post next(fresh);
		if (quoted) {
			// what is quoted shows no quote of its own
			next.quote = old.quote;
			next.quoteGone = old.quoteGone;
		}
		next.booster = old.booster;
		next.timelineId = old.timelineId;
		old = next;
	});
}


bool
MainWindow::_HasPost(const AccountRef& account, const BString& id)
{
	bool found = false;
	_ForEachPost(account, id, [&](Post&, bool) { found = true; });
	return found;
}


// Somebody changed it: the rows show it as it is now.
void
MainWindow::_LoadPost(const AccountRef& account, const BString& id)
{
	const BString accountID(account->id);
	const BString busy = BString(accountID) << "/post/" << id;
	const BString again = BString(busy) << "/again";
	if (!is_id(id))
		return;
	if (!fBusy.insert(busy).second) {
		// changed once more while it was on its way
		fBusy.insert(again);
		return;
	}
	fCourier.Do([=](int32* cancelled) -> Finish {
		PostRef post;
		const Answer answer = load_post(accountID, id, &post, cancelled);
		return [=] {
			fBusy.erase(busy);
			if (answer.IsOk())
				_ReplacePost(account, post);
			if (fBusy.erase(again) != 0)
				_LoadPost(account, id);
		};
	});
}


void
MainWindow::_RemovePost(const AccountRef& account, const BString& id)
{
	if (id.IsEmpty())
		return;
	const auto clean = [&](const FeedRef& page) {
		if (page->account != account)
			return;
		const auto gone = [&](const RowRef& row) {
			return row->kind == ROW_POST && (row->post->id == id
				|| row->post->timelineId == id);
		};
		const size_t count = page->rows.size() + page->fresh.size();
		page->rows.erase(std::remove_if(page->rows.begin(),
			page->rows.end(), gone), page->rows.end());
		page->fresh.erase(std::remove_if(page->fresh.begin(),
			page->fresh.end(), gone), page->fresh.end());
		if (page->rows.size() + page->fresh.size() != count)
			_ShowPage(page);
	};
	for (std::map<BString, FeedRef>::iterator i = fPages.begin();
			i != fPages.end(); ++i) {
		clean(i->second);
	}
	for (size_t i = 0; i < fSide.size(); i++) {
		if (fSide[i]->place != (BString("thread/") << id))
			clean(fSide[i]);
	}
}


void
MainWindow::_ActionFailed(const AccountRef& account, const Answer& answer)
{
	_CheckAnswer(account, answer);
	if (fNoteKind == NOTE_OFFLINE || fNoteKind == NOTE_SIGN_IN)
		return;
	const BString text(error_text(answer));
	_ShowNote(NOTE_ERROR, text.IsEmpty()
		? B_TRANSLATE("The server did not do this.") : text.String());
}


void
MainWindow::_Toggle(const Target& target, const char* on, const char* off,
	bool Post::* flag, int64 Post::* count)
{
	const AccountRef account(target.account);
	const BString id(target.post->id);
	const BString busy = BString(account->id) << "/" << on << "/" << id;
	if (!fBusy.insert(busy).second)
		return;
	const bool turnOn = !((*target.post).*flag);
	const auto set = [=](bool value) {
		_ForEachPost(account, id, [=](Post& post, bool) {
			if (post.*flag == value)
				return;
			post.*flag = value;
			if (count != NULL)
				post.*count = std::max(post.*count + (value ? 1 : -1),
					(int64)0);
		});
	};
	set(turnOn);
	BString path("/api/v1/statuses/");
	path << id << "/" << (turnOn ? on : off);
	fActions.Do([=](int32* cancelled) -> Finish {
		const Answer answer = change(account->id, "POST", path, cancelled);
		return [=] {
			fBusy.erase(busy);
			if (!answer.IsOk()) {
				set(!turnOn);
				_ActionFailed(account, answer);
				return;
			}
			const PostRef post = read_post(answer.json);
			if (post == NULL || post->id != id)
				return;
			// the count of a server may be of before this
			(*post).*flag = turnOn;
			_ReplacePost(account, post);
		};
	});
}


void
MainWindow::_ChangePerson(const AccountRef& account, const PersonRef& person,
	const char* what)
{
	const BString id(person->id);
	const BString busy = BString(account->id) << "/person/" << id;
	if (!is_id(id) || !fBusy.insert(busy).second)
		return;
	const BString command(what);
	BString path("/api/v1/accounts/");
	path << id << "/" << what;
	const BString accountID(account->id);
	fActions.Do([=](int32* cancelled) -> Finish {
		const Answer answer = change(accountID, "POST", path, cancelled);
		return [=] {
			fBusy.erase(busy);
			if (!answer.IsOk()) {
				_ActionFailed(account, answer);
				return;
			}
			const Relation relation = read_relation(answer.json);
			const auto update = [&](const FeedRef& page) {
				if (page->account != account || page->rows.empty()
					|| page->rows[0]->kind != ROW_PROFILE
					|| page->rows[0]->person->id != id) {
					return;
				}
				const RowRef row = std::make_shared<Row>(*page->rows[0]);
				row->relation = relation;
				page->rows[0] = row;
				_ShowPage(page);
			};
			for (size_t i = 0; i < fSide.size(); i++)
				update(fSide[i]);
			if (command != "mute" && command != "block")
				return;
			// their posts are not wanted in the timelines from here on
			for (std::map<BString, FeedRef>::iterator i = fPages.begin();
					i != fPages.end(); ++i) {
				const FeedRef page = i->second;
				if (page->account != account
					|| !has_new_posts(page->place)) {
					continue;
				}
				const auto gone = [&](const RowRef& row) {
					return row->kind == ROW_POST
						&& (row->post->author->id == id
							|| (row->post->booster != NULL
								&& row->post->booster->id == id));
				};
				page->rows.erase(std::remove_if(page->rows.begin(),
					page->rows.end(), gone), page->rows.end());
				page->fresh.erase(std::remove_if(page->fresh.begin(),
					page->fresh.end(), gone), page->fresh.end());
				_ShowPage(page);
			}
		};
	});
}


void
MainWindow::_Vote(const Target& target)
{
	const RowRef row(target.row);
	if (target.post == NULL || target.post->poll == NULL
		|| !is_id(target.post->poll->id)) {
		return;
	}
	std::vector<BString> choices;
	for (size_t i = 0; i < row->votes.size(); i++) {
		if (row->votes[i]) {
			BString number;
			number << (int32)i;
			choices.push_back(number);
		}
	}
	const BString busy = BString("vote/") << target.post->poll->id;
	if (choices.empty() || !fBusy.insert(busy).second)
		return;
	JsonText body;
	body.Add("choices", choices);
	const BString text(body.Finish());
	BString path("/api/v1/polls/");
	path << target.post->poll->id << "/votes";
	const AccountRef account(target.account);
	const BString accountID(account->id);
	const BString id(target.post->id);
	fActions.Do([=](int32* cancelled) -> Finish {
		const Answer answer = change(accountID, "POST", path, cancelled,
			text);
		return [=] {
			fBusy.erase(busy);
			const std::shared_ptr<Poll> poll = answer.IsOk()
				? read_poll(answer.json) : std::shared_ptr<Poll>();
			if (poll == NULL) {
				_ActionFailed(account, answer);
				return;
			}
			_ForEachPost(account, id, [&](Post& post, bool) {
				post.poll = poll;
			});
		};
	});
}


void
MainWindow::_Translate(const Target& target)
{
	const RowRef row(target.row);
	PostList* const list = target.list;
	if (row->translated) {
		row->translated = false;
		list->RowChanged(row);
		return;
	}
	if (!row->translation.text.IsEmpty()) {
		row->translated = true;
		list->RowChanged(row);
		return;
	}
	const BString busy = BString("translate/") << target.post->id;
	if (!fBusy.insert(busy).second)
		return;
	BString path("/api/v1/statuses/");
	path << target.post->id << "/translate";
	const AccountRef account(target.account);
	const BString accountID(account->id);
	fActions.Do([=](int32* cancelled) -> Finish {
		const Answer answer = change(accountID, "POST", path, cancelled);
		return [=] {
			fBusy.erase(busy);
			if (!answer.IsOk()) {
				_ActionFailed(account, answer);
				return;
			}
			row->translation.SetTo(answer.json.GetString("content", ""));
			row->translatedBy = clean_line(answer.json.GetString("provider",
				""), 100);
			row->translated = !row->translation.text.IsEmpty();
			list->RowChanged(row);
		};
	});
}


void
MainWindow::_OpenLink(const Target& target, const TextLink& link)
{
	if (link.kind == LINK_PERSON && target.post != NULL) {
		const std::vector<Post::Mention>& mentions = target.post->mentions;
		for (size_t i = 0; i < mentions.size(); i++) {
			if (mentions[i].web == link.address && is_id(mentions[i].id)) {
				_OpenPersonID(target.account, mentions[i].id,
					mentions[i].address);
				return;
			}
		}
	}
	if (link.kind == LINK_TAG) {
		const Row& row = *target.row;
		const PostText& text = row.kind == ROW_PROFILE ? row.person->about
			: row.translated ? row.translation : row.post->text;
		BString tag;
		text.text.CopyInto(tag, link.start, link.end - link.start);
		tag.Trim();
		tag.RemoveFirst("#");
		_OpenTag(target.account, tag);
		return;
	}
	open_address(link.address);
}


void
MainWindow::_OpenMedia(const Media& media)
{
	if (!is_web_address(media.address))
		return;
	if (media.kind == MEDIA_VIDEO || media.kind == MEDIA_SOUND
		|| media.kind == MEDIA_MOVING) {
		const char* const arguments[] = { media.address.String() };
		if (be_roster->Launch("application/x-vnd.Haiku-MediaPlayer", 1,
				arguments) == B_OK) {
			return;
		}
	}
	open_address(media.address);
}


void
MainWindow::_Compose(const AccountRef& account, const PostRef& post,
	uint32 command)
{
	if (account == NULL || account->me == NULL)
		return;
	std::vector<AccountRef> accounts;
	for (size_t i = 0; i < fAccounts.size(); i++) {
		if (fAccounts[i]->me != NULL)
			accounts.push_back(fAccounts[i]);
	}
	ComposeWindow* const window = new ComposeWindow(this, accounts, account);
	if (command == kMsgQuote) {
		window->View()->SetQuote(std::make_shared<Post>(*post));
		window->KeepAccount();
	}
	_ShowCompose(window);
}


void
MainWindow::_ShowCompose(ComposeWindow* window)
{
	for (size_t i = fComposing.size(); i-- > 0;) {
		if (!fComposing[i].IsValid())
			fComposing.erase(fComposing.begin() + i);
	}
	// a messenger, because the window goes away by itself
	fComposing.push_back(BMessenger(window));
	window->Show();
}


void
MainWindow::_DeletePost(const AccountRef& account, const PostRef& post,
	bool redraft)
{
	const BString accountID(account->id);
	const BString id(post->id);
	fActions.Do([=](int32* cancelled) -> Finish {
		PostRef now;
		BString text;
		BString warning;
		Answer answer;
		if (redraft) {
			// all of it first: without it nothing is taken away
			answer = load_post(accountID, id, &now, cancelled);
			if (answer.IsOk() && now->poll != NULL) {
				// the votes would be gone
				answer.status = B_NOT_SUPPORTED;
			}
			if (answer.IsOk()) {
				answer = load_source(accountID, id, &text, &warning,
					cancelled);
			}
		}
		const bool loaded = answer.IsOk();
		if (loaded) {
			BString path("/api/v1/statuses/");
			path << id;
			answer = change(accountID, "DELETE", path, cancelled);
		}
		return [=] {
			const bool unsure = redraft && loaded && answer.MayHaveArrived();
			if (!answer.IsOk() && !unsure) {
				_ActionFailed(account, answer);
				return;
			}
			if (unsure)
				_CheckAnswer(account, answer);
			else {
				_RemovePost(account, id);
				if (!fSide.empty() && fSide.back()->place
						== (BString("thread/") << id)) {
					if (fSide.size() > 1)
						_Back();
					else
						_CloseSide();
				}
			}
			if (!redraft)
				return;
			ComposeWindow* const window = new ComposeWindow(this,
				std::vector<AccountRef>(1, account), account);
			window->KeepAccount();
			window->View()->SetRedraft(now, text, warning);
			if (unsure) {
				window->View()->ShowMessage(B_TRANSLATE("The server did not "
					"answer. The old post may still be there: look before "
					"you publish this one."));
			}
			_ShowCompose(window);
		};
	});
}


void
MainWindow::_PostCommand(uint32 command, const Target& target)
{
	if (target.post == NULL || target.account == NULL
		|| target.account->me == NULL) {
		return;
	}
	const AccountRef account(target.account);
	const PostRef post(target.post);
	const bool own = post->author->id == account->me->id;
	switch (command) {
		case kMsgReply:
			_OpenThread(account, post, true);
			break;
		case kMsgBoost:
			if (post->visibility <= VISIBLE_UNLISTED
				|| (own && post->visibility == VISIBLE_FOLLOWERS)) {
				_Toggle(target, "reblog", "unreblog", &Post::boosted,
					&Post::boosts);
			}
			break;
		case kMsgLike:
			_Toggle(target, "favourite", "unfavourite", &Post::liked,
				&Post::likes);
			break;
		case kMsgSave:
			_Toggle(target, "bookmark", "unbookmark", &Post::saved, NULL);
			break;
		case kMsgMuteConversation:
			_Toggle(target, "mute", "unmute", &Post::muted, NULL);
			break;
		case kMsgQuote:
			if (post->canQuote && account->limits.version >= 7)
				_Compose(account, post, kMsgQuote);
			break;
		case kMsgTranslate:
			_Translate(target);
			break;
		case kMsgCopyLink:
			copy_text(post->web);
			break;
		case kMsgOpenPost:
			open_address(post->web);
			break;
		case kMsgMute:
			_ChangePerson(account, post->author, "mute");
			break;
		case kMsgReport:
			(new ReportWindow(this, account->id, account->server,
				post->author, post))->Show();
			break;
		case kMsgBlock:
		{
			BMessage* const answer = new BMessage(kMsgBlockAnswer);
			answer->AddString("account", account->id);
			answer->AddString("person", post->author->id);
			const BString title(word_with("block", "name",
				post->author->user));
			BAlert* const alert = new BAlert(title, BString(title) << "\n\n"
				<< B_TRANSLATE("You will not see each other's posts any "
					"more."), title, word("cancel"), NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(1, B_ESCAPE);
			alert->Go(new BInvoker(answer, this));
			break;
		}
		case kMsgEdit:
		{
			if (!own || post->poll != NULL)
				break;
			const BString accountID(account->id);
			const BString id(post->id);
			fActions.Do([=](int32* cancelled) -> Finish {
				// as it is now: it may have been changed elsewhere
				PostRef now;
				BString text;
				BString warning;
				Answer answer = load_post(accountID, id, &now, cancelled);
				if (answer.IsOk() && now->poll != NULL)
					answer.status = B_NOT_SUPPORTED;
				if (answer.IsOk()) {
					answer = load_source(accountID, id, &text, &warning,
						cancelled);
				}
				return [=] {
					if (!answer.IsOk()) {
						_ActionFailed(account, answer);
						return;
					}
					ComposeWindow* const window = new ComposeWindow(this,
						std::vector<AccountRef>(1, account), account);
					window->KeepAccount();
					window->SetTitle(word("composeEdit"));
					window->View()->SetEdit(now, text, warning);
					_ShowCompose(window);
				};
			});
			break;
		}
		case kMsgRedraft:
		case kMsgDelete:
		{
			const bool redraft = command == kMsgRedraft;
			if (!own || (redraft && post->poll != NULL))
				break;
			BMessage* const answer = new BMessage(kMsgDeleteAnswer);
			answer->AddString("account", account->id);
			answer->AddString("post", post->id);
			answer->AddBool("redraft", redraft);
			const BString title(word(redraft ? "redraftTitle"
				: "deleteTitle"));
			BAlert* const alert = new BAlert(title, BString(title) << "\n\n"
				<< word(redraft ? "redraftBody" : "deleteBody"),
				word(redraft ? "redraft" : "delete"), word("cancel"), NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(1, B_ESCAPE);
			alert->Go(new BInvoker(answer, this));
			fDelete = post;
			break;
		}
	}
}


void
MainWindow::_Search()
{
	const BString text(clean_line(fSearch->Text(), 1000));
	if (text.IsEmpty() || fAccount == NULL)
		return;
	const BString place = BString("search/") << text;
	// only the last one is kept
	for (std::map<BString, FeedRef>::iterator i = fPages.begin();
			i != fPages.end();) {
		if (i->second->place.StartsWith("search/") && i->second != fPage)
			i = fPages.erase(i);
		else
			++i;
	}
	if (fPage != NULL && fPage->place == place)
		_Load(fPage, false);
	else
		_GoTo(fAccount, place);
}


// #pragma mark - PostListListener


void
MainWindow::RowOpened(PostList* list, RowRef row)
{
	const Target target = _TargetOf(list, row);
	if (target.account == NULL)
		return;
	if (row->kind == ROW_TAG) {
		_OpenTag(target.account, BString(row->title.String() + 1));
		return;
	}
	if (target.post != NULL && !row->chosen)
		_OpenThread(target.account, target.post);
	else if (row->kind == ROW_LINE && row->person != NULL)
		_OpenPerson(target.account, row->person);
	if (!row->conversation.IsEmpty() && row->unread) {
		row->unread = false;
		list->RowChanged(row);
		target.account->unreadMessages = std::max(
			target.account->unreadMessages - 1, (int32)0);
		_ShowCounts();
		BString path("/api/v1/conversations/");
		path << row->conversation << "/read";
		const BString id(target.account->id);
		fActions.Do([id, path](int32* cancelled) -> Finish {
			change(id, "POST", path, cancelled);
			return Finish();
		});
	}
}


void
MainWindow::SpotPressed(PostList* list, RowRef row, const Spot& spot,
	BPoint screen)
{
	const Target target = _TargetOf(list, row);
	if (target.account == NULL)
		return;
	const Post* const post = target.post.get();
	switch (spot.kind) {
		case SPOT_PERSON:
			if (target.row->kind == ROW_LINE)
				_OpenPerson(target.account, row->person);
			else if (target.person != NULL)
				_OpenPerson(target.account, target.person);
			break;
		case SPOT_BOOSTER:
			if (post != NULL && post->booster != NULL)
				_OpenPerson(target.account, post->booster);
			break;
		case SPOT_LINK:
		{
			if (post == NULL)
				break;
			const std::vector<TextLink>& links = row->translated
				? row->translation.links : post->text.links;
			if (spot.index < (int32)links.size())
				_OpenLink(target, links[spot.index]);
			break;
		}
		case SPOT_ABOUT_LINK:
			if (spot.index < (int32)row->person->about.links.size())
				_OpenLink(target, row->person->about.links[spot.index]);
			break;
		case SPOT_FIELD_LINK:
			if (spot.index < (int32)row->person->fields.size()
				&& spot.part < (int32)row->person->fields[spot.index].value
					.links.size()) {
				open_address(row->person->fields[spot.index].value
					.links[spot.part].address);
			}
			break;
		case SPOT_MEDIA:
			if (post != NULL && spot.index < (int32)post->media.size())
				_OpenMedia(post->media[spot.index]);
			break;
		case SPOT_REPLY:
			_PostCommand(kMsgReply, target);
			break;
		case SPOT_BOOST:
			_PostCommand(kMsgBoost, target);
			break;
		case SPOT_LIKE:
			_PostCommand(kMsgLike, target);
			break;
		case SPOT_SAVE:
			_PostCommand(kMsgSave, target);
			break;
		case SPOT_MORE:
			MenuAsked(list, row, screen);
			break;
		case SPOT_VOTE:
			_Vote(target);
			break;
		case SPOT_QUOTE:
			if (post != NULL && post->quote != NULL)
				_OpenThread(target.account, post->quote);
			break;
		default:
			break;
	}
}


void
MainWindow::MenuAsked(PostList* list, RowRef row, BPoint screen)
{
	const Target target = _TargetOf(list, row);
	if (target.post == NULL)
		return;
	BPopUpMenu* const menu = new BPopUpMenu("post", false, false);
	_FillPostMenu(menu, false);
	_UpdatePostMenu(menu, target);
	menu->SetTargetForItems(this);
	fMenuTarget = target;
	menu->SetAsyncAutoDestruct(true);
	menu->Go(screen, true, true, true);
}


void
MainWindow::ProfileButton(PostList* list, RowRef row, bool follow)
{
	const Target target = _TargetOf(list, row);
	if (target.account == NULL)
		return;
	if (follow) {
		const Relation& relation = row->relation;
		_ChangePerson(target.account, row->person, relation.blocking
			? "unblock" : relation.following || relation.requested
			? "unfollow" : "follow");
		return;
	}
	if (target.account->me == NULL)
		return;
	ComposeWindow* const window = new ComposeWindow(this,
		std::vector<AccountRef>(1, target.account), target.account);
	window->View()->SetVisibility(VISIBLE_DIRECT);
	window->View()->SetText(BString("@") << row->person->address << " ");
	_ShowCompose(window);
}


void
MainWindow::ProfileTab(PostList* list, RowRef row, int32 tab)
{
	const FeedRef page = list == fList ? fPage : fSide.empty() ? FeedRef()
		: fSide.back();
	if (page == NULL || page->tab == tab)
		return;
	page->tab = tab;
	const RowRef next = std::make_shared<Row>(*row);
	next->tab = tab;
	page->rows.assign(1, next);
	page->older.Truncate(0);
	page->loading = false;
	page->loaded = false;
	_Load(page, false);
}


void
MainWindow::EndReached(PostList* list)
{
	const FeedRef page = list == fList ? fPage : fSide.empty() ? FeedRef()
		: fSide.back();
	// after an error somebody has to ask
	if (page != NULL && page->loaded && !page->failed
		&& !page->older.IsEmpty() && page->rows.size() < kMostRows * 5) {
		_Load(page, true);
	}
}


void
MainWindow::EmptyButton(PostList* list)
{
	if (fAccount == NULL) {
		PostMessage(kMsgAddAccount);
		return;
	}
	const FeedRef page = list == fList ? fPage : fSide.empty() ? FeedRef()
		: fSide.back();
	if (page == NULL)
		return;
	if (page->failed && page->account->signedOut) {
		BMessage again(kMsgSignInAgain);
		again.AddString("account", page->account->id);
		PostMessage(&again);
	} else if (page->failed) {
		page->failed = false;
		_Load(page, page->loaded && !page->older.IsEmpty());
	} else if (page->place == "home")
		_GoTo(page->account, "explore");
}


void
MainWindow::SelectionChanged(PostList* list)
{
	const RowRef row = list->Selection();
	if (row == NULL)
		return;
	if (list == fList && fPage != NULL)
		fPage->selected = row->id;
	else if (list == fSideList && !fSide.empty())
		fSide.back()->selected = row->id;
}


// #pragma mark - messages


void
MainWindow::MenusBeginning()
{
	const bool account = fAccount != NULL;
	for (size_t i = 0; i < fNeedAccount.size(); i++)
		fNeedAccount[i]->SetEnabled(account);
	for (size_t i = 0; i < fPlaceItems.size(); i++) {
		fPlaceItems[i]->SetEnabled(account);
		fPlaceItems[i]->SetMarked(fPage != NULL
			&& fPage->place == kPlaces[i].place);
	}
	fShowBoosts->SetMarked(fSettings.showBoosts);
	fShowReplies->SetMarked(fSettings.showReplies);
	BTextView* const text = dynamic_cast<BTextView*>(CurrentFocus());
	bool redo = false;
	const undo_state state = text != NULL ? text->UndoState(&redo)
		: B_UNDO_UNAVAILABLE;
	fUndo->SetEnabled(state != B_UNDO_UNAVAILABLE && !redo);
	fRedo->SetEnabled(state != B_UNDO_UNAVAILABLE && redo);
	_UpdatePostMenu(fPostMenu, _Target());
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCourier:
			Courier::Arrived(message);
			break;
		case B_NODE_MONITOR:
			_LoadAccounts();
			break;
		case kMsgPlace:
		{
			const char* const id = fPlaces->SelectedId();
			const char* const slash = id != NULL ? strchr(id, '/') : NULL;
			if (slash != NULL) {
				const BString place(slash + 1);
				_GoTo(_AccountFor(BString(id, slash - id)), place);
			}
			break;
		}
		case kMsgPlaceItem:
			_GoTo(fAccount, message->GetString("place", "home"));
			break;
		case kMsgNewPost:
			_Compose(fAccount, PostRef(), 0);
			break;
		case kMsgCheck:
			_CheckAll(true);
			break;
		case kMsgMarkRead:
		{
			if (fAccount == NULL)
				break;
			_MarkNotificationsRead();
			const FeedRef page = _PageFor(fAccount, "messages");
			for (size_t i = 0; i < page->rows.size(); i++) {
				const RowRef& row = page->rows[i];
				if (!row->unread)
					continue;
				row->unread = false;
				BString path("/api/v1/conversations/");
				path << row->conversation << "/read";
				const BString id(fAccount->id);
				fActions.Do([id, path](int32* cancelled) -> Finish {
					change(id, "POST", path, cancelled);
					return Finish();
				});
			}
			const FeedRef notes = _PageFor(fAccount, "notifications");
			for (size_t i = 0; i < notes->rows.size(); i++)
				notes->rows[i]->unread = false;
			if (page->loaded)
				fAccount->unreadMessages = 0;
			fList->PostsChanged();
			_ShowCounts();
			break;
		}
		case kMsgSearchNow:
			_Search();
			break;
		case kMsgFocusSearch:
			fSearch->MakeFocus(true);
			fSearch->TextView()->SelectAll();
			break;
		case kMsgShowBoosts:
			fSettings.showBoosts = !fSettings.showBoosts;
			_SaveSettings();
			SettingsWindow::Changed(fSettings);
			if (fPage != NULL)
				_ShowPage(fPage);
			break;
		case kMsgShowReplies:
			fSettings.showReplies = !fSettings.showReplies;
			_SaveSettings();
			SettingsWindow::Changed(fSettings);
			if (fPage != NULL)
				_ShowPage(fPage);
			break;
		case kMsgToTop:
			if (!fSide.empty() && CurrentFocus() == fSideList)
				fSideList->ScrollToTop();
			else
				fList->ScrollToTop();
			break;
		case kMsgCloseSide:
			_CloseSide();
			break;
		case kMsgBack:
			_Back();
			break;
		case kMsgNewItems:
			_ShowFresh();
			break;
		case kMsgNote:
		{
			const note kind = fNoteKind;
			_ShowNote(NOTE_NONE);
			if (kind == NOTE_OFFLINE)
				_CheckAll(true);
			else if (kind == NOTE_SIGN_IN && fAccount != NULL) {
				BMessage again(kMsgSignInAgain);
				again.AddString("account", fAccount->id);
				PostMessage(&again);
			}
			break;
		}
		case kMsgNotifyTab:
		case kMsgPublicTab:
		{
			const int32 tab = message->what == kMsgNotifyTab
				? fNotifyTabs->Value() : fPublicTabs->Value();
			if (fPage == NULL || fPage->tab == tab)
				break;
			fPage->tab = tab;
			fPage->rows.clear();
			fPage->fresh.clear();
			fPage->freshCut = false;
			fPage->older.Truncate(0);
			fPage->loading = false;
			fPage->loaded = false;
			_Load(fPage, false);
			break;
		}
		case kMsgTick:
			fTicks++;
			_CheckAll(false);
			// "3m" is "4m" by now
			fList->Invalidate();
			fSideList->Invalidate();
			break;
		case kMsgStream:
			_StreamEvent(message);
			break;
		case kMsgDue:
		{
			const BString id(message->GetString("account", ""));
			const BString event(message->GetString("event", ""));
			fDue.erase(BString(id) << "/" << event);
			const AccountRef account = _AccountFor(id);
			if (account == NULL)
				break;
			if (event == "update") {
				const FeedRef home = _PageFor(account, "home");
				if (home->loaded)
					_Refresh(home, false);
			} else if (event == "notification")
				_CheckNotifications(account);
			else
				_CheckMessages(account);
			break;
		}
		case kMsgPosted:
		{
			const AccountRef account = _AccountFor(
				message->GetString("account", ""));
			if (account == NULL)
				break;
			const BString post(message->GetString("post", ""));
			if (is_id(post) && _HasPost(account, post))
				_LoadPost(account, post);
			else
				_Refresh(_PageFor(account, "home"), true);
			if (!fSide.empty())
				_LoadThread(fSide.back());
			break;
		}
		case kMsgAddAccount:
			(new SignInWindow(this))->Show();
			break;
		case kMsgSignInAgain:
		{
			const AccountRef account = _AccountFor(
				message->GetString("account", ""));
			if (account != NULL) {
				(new SignInWindow(this, account->id, account->server))
					->Show();
			}
			break;
		}
		case kMsgSignedIn:
		{
			_LoadAccounts();
			const AccountRef account = _AccountFor(
				message->GetString("account", ""));
			if (account == NULL)
				break;
			account->signedOut = false;
			// the old connection ended when the server refused it
			fStreams.erase(account->id);
			account->streams = false;
			_ShowNote(NOTE_NONE);
			_GoTo(account, "home");
			_LoadAccount(account);
			_CheckAll(true);
			break;
		}
		case kMsgSignOut:
		{
			const AccountRef account = _AccountFor(
				message->GetString("account", ""));
			if (account == NULL)
				break;
			BMessage* const answer = new BMessage(kMsgSignOutAnswer);
			answer->AddString("account", account->id);
			BString text(B_TRANSLATE("Log out of %account%?\n\nThe account "
				"also goes out of Online accounts. Your posts stay at the "
				"server."));
			text.ReplaceAll("%account%", account->address);
			BAlert* const alert = new BAlert(word("logout"), text,
				word("logout"), word("cancel"), NULL, B_WIDTH_AS_USUAL,
				B_WARNING_ALERT);
			alert->SetShortcut(1, B_ESCAPE);
			alert->Go(new BInvoker(answer, this));
			break;
		}
		case kMsgSignOutAnswer:
			if (message->GetInt32("which", 1) == 0)
				_SignOut(message->GetString("account", ""));
			break;
		case kMsgBlockAnswer:
		{
			const AccountRef account = _AccountFor(
				message->GetString("account", ""));
			if (message->GetInt32("which", 1) != 0 || account == NULL)
				break;
			Person person;
			person.id = message->GetString("person", "");
			_ChangePerson(account, std::make_shared<const Person>(person),
				"block");
			break;
		}
		case kMsgDeleteAnswer:
		{
			const AccountRef account = _AccountFor(
				message->GetString("account", ""));
			const PostRef post(fDelete);
			if (message->GetInt32("which", 1) == 0 && account != NULL
				&& post != NULL && post->id == message->GetString("post", "")) {
				_DeletePost(account, post, message->GetBool("redraft",
					false));
			}
			break;
		}
		case kMsgSettingsWindow:
			SettingsWindow::Open(BMessenger(this), fSettings);
			break;
		case kMsgSettingsChanged:
		{
			const Settings before(fSettings);
			fSettings.Read(*message);
			_SaveSettings();
			if ((before.showMedia != fSettings.showMedia
					|| before.showWarned != fSettings.showWarned)) {
				const auto update = [this](const FeedRef& page) {
					for (size_t i = 0; i < page->rows.size(); i++) {
						page->rows[i]->showMedia = fSettings.showMedia;
						page->rows[i]->showText = fSettings.showWarned;
					}
					for (size_t i = 0; i < page->fresh.size(); i++) {
						page->fresh[i]->showMedia = fSettings.showMedia;
						page->fresh[i]->showText = fSettings.showWarned;
					}
				};
				for (std::map<BString, FeedRef>::iterator i = fPages.begin();
						i != fPages.end(); ++i) {
					update(i->second);
				}
				for (size_t i = 0; i < fSide.size(); i++)
					update(fSide[i]);
				fList->PostsChanged();
				fSideList->PostsChanged();
			}
			if (fPage != NULL)
				_ShowPage(fPage);
			break;
		}
		case kMsgAbout:
			be_app->PostMessage(B_ABOUT_REQUESTED);
			break;
		case kMsgOpenNotification:
		{
			const AccountRef account = _AccountFor(
				message->GetString("account", ""));
			if (account != NULL)
				_GoTo(account, "notifications");
			break;
		}
		case B_COPY:
		{
			const Target target = _Target();
			if (target.post != NULL)
				copy_text(target.post->text.text);
			break;
		}
		case kMsgReply:
		case kMsgBoost:
		case kMsgQuote:
		case kMsgLike:
		case kMsgSave:
		case kMsgTranslate:
		case kMsgCopyLink:
		case kMsgOpenPost:
		case kMsgMuteConversation:
		case kMsgMute:
		case kMsgBlock:
		case kMsgReport:
		case kMsgEdit:
		case kMsgRedraft:
		case kMsgDelete:
		{
			// the menu under a post is about that post, whatever is selected
			BMenuItem* source = NULL;
			message->FindPointer("source", (void**)&source);
			const bool bar = source != NULL
				&& fPostMenu->IndexOf(source) >= 0;
			_PostCommand(message->what, bar || source == NULL ? _Target()
				: fMenuTarget);
			break;
		}
		default:
			BWindow::MessageReceived(message);
			break;
	}
}
