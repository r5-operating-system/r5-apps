/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The settings of Postan.
 */


#include "PostanSettings.h"

#include <Autolock.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <Locker.h>
#include <StringView.h>

#include <OnlineAccounts.h>
#include <R5IconView.h>

#include <string.h>

#include "AppParts.h"
#include "Icons.h"
#include "WindowParts.h"
#include "Words.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SettingsWindow"


using namespace BAppearanceKit;
using namespace BOnlineKit;


enum {
	kMsgBox = 'swbo'
};

static BLocker sLock("settings window");
static BMessenger sWindow;

static const struct {
	const char*			page;
	bool Settings::*	value;
	const char*			label;
} kBoxes[] = {
	{ "notifications", &Settings::notify,
		B_TRANSLATE_MARK("Show notifications") },
	{ "notifications", &Settings::notifyMentions,
		B_TRANSLATE_MARK("Replies, mentions and quotes") },
	{ "notifications", &Settings::notifyFollows,
		B_TRANSLATE_MARK("New followers") },
	{ "notifications", &Settings::notifyBoosts,
		B_TRANSLATE_MARK("Boosts") },
	{ "notifications", &Settings::notifyLikes,
		B_TRANSLATE_MARK("Likes") },
	{ "notifications", &Settings::notifyOther,
		B_TRANSLATE_MARK("Polls and other news") },
	{ "reading", &Settings::showBoosts,
		B_TRANSLATE_MARK("Show boosts in Home") },
	{ "reading", &Settings::showReplies,
		B_TRANSLATE_MARK("Show replies in Home") },
	{ "reading", &Settings::showMedia,
		B_TRANSLATE_MARK("Always show sensitive pictures") },
	{ "reading", &Settings::showWarned,
		B_TRANSLATE_MARK("Always show posts with a content warning") }
};


void
SettingsWindow::Open(const BMessenger& main, const Settings& settings)
{
	BAutolock locker(sLock);
	if (sWindow.LockTargetWithTimeout(500000) == B_OK) {
		BLooper* looper = NULL;
		sWindow.Target(&looper);
		static_cast<BWindow*>(looper)->Activate();
		looper->Unlock();
		return;
	}
	SettingsWindow* const window = new SettingsWindow(main, settings);
	window->Show();
	sWindow = BMessenger(window);
}


void
SettingsWindow::Changed(const Settings& settings)
{
	BAutolock locker(sLock);
	BMessage changed(kMsgSettingsChanged);
	settings.Write(&changed);
	sWindow.SendMessage(&changed);
}


SettingsWindow::SettingsWindow(const BMessenger& main,
	const Settings& settings)
	:
	BSettingsWindow(B_TRANSLATE("Postan settings"), kAppName),
	fMain(main),
	fSettings(settings),
	fOriginal(settings)
{
	fAccounts = new BGroupView(B_VERTICAL, px(10));
	AddPage("accounts", B_TRANSLATE("Accounts"),
		B_TRANSLATE("The Mastodon accounts that you use here"), fAccounts);
	AddPage("notifications", B_TRANSLATE("Notifications"),
		B_TRANSLATE("What you get a notification of"),
		_CheckPage("notifications"));
	AddPage("reading", B_TRANSLATE("Reading"),
		B_TRANSLATE("What the timelines show"), _CheckPage("reading"));
	_FillAccounts();
	_Show();
	SelectPage("accounts");
	BOnlineAccountRoster::Default()->StartWatching(BMessenger(this));
	CenterOnScreen();
}


SettingsWindow::~SettingsWindow()
{
	BOnlineAccountRoster::Default()->StopWatching(BMessenger(this));
}


BView*
SettingsWindow::_CheckPage(const char* page)
{
	BGroupView* const view = new BGroupView(B_VERTICAL, px(6));
	for (size_t i = 0; i < B_COUNT_OF(kBoxes); i++) {
		if (strcmp(kBoxes[i].page, page) != 0)
			continue;
		BMessage* const message = new BMessage(kMsgBox);
		message->AddInt32("index", i);
		fBoxes[i] = new BCheckBox(NULL, B_TRANSLATE_NOCOLLECT(
			kBoxes[i].label), message);
		fBoxes[i]->SetTarget(this);
		// what is under "Show notifications" belongs to it
		BLayoutBuilder::Group<>(view)
			.AddGroup(B_HORIZONTAL, 0)
				.SetInsets(kBoxes[i].value != &Settings::notify
					&& kBoxes[i].page[0] == 'n' ? px(20) : 0, 0, 0, 0)
				.Add(fBoxes[i])
				.AddGlue()
			.End();
	}
	view->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	return view;
}


void
SettingsWindow::_FillAccounts()
{
	BGroupLayout* const layout = fAccounts->GroupLayout();
	while (layout->CountItems() > 0) {
		BLayoutItem* const item = layout->RemoveItem((int32)0);
		BView* const view = item->View();
		if (view != NULL) {
			view->RemoveSelf();
			delete view;
		} else
			delete item;
	}
	BOnlineAccountRoster* const roster = BOnlineAccountRoster::Default();
	for (int32 i = 0; i < roster->CountAccounts(); i++) {
		BOnlineAccount account;
		if (roster->GetAccountAt(i, &account) != B_OK
			|| strcmp(account.Provider(), B_ONLINE_PROVIDER_MASTODON) != 0) {
			continue;
		}
		BStringView* const name = make_label("name", account.DisplayName());
		name->SetFont(be_bold_font);
		BMessage* const again = new BMessage(kMsgSignInAgain);
		again->AddString("account", account.ID());
		BMessage* const out = new BMessage(kMsgSignOut);
		out->AddString("account", account.ID());
		BButton* const againButton = new BButton("again",
			B_TRANSLATE("Sign in again"), again);
		BButton* const outButton = new BButton("out", word("logout"), out);
		BGroupView* const row = new BGroupView(B_HORIZONTAL, px(10));
		BLayoutBuilder::Group<>(row)
			.Add(new BIconView("person", icon(ICON_PERSON, px(32))))
			.AddGroup(B_VERTICAL, 0)
				.Add(name)
				.Add(make_label("address", account.Address()))
			.End()
			.Add(againButton)
			.Add(outButton);
		layout->AddView(row);
		againButton->SetTarget(fMain);
		outButton->SetTarget(fMain);
	}
	BButton* const add = new BButton("add",
		B_TRANSLATE("Add account" B_UTF8_ELLIPSIS),
		new BMessage(kMsgAddAccount));
	BGroupView* const last = new BGroupView(B_HORIZONTAL, 0);
	last->GroupLayout()->AddView(add);
	last->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	layout->AddView(last);
	add->SetTarget(fMain);
	layout->AddItem(BSpaceLayoutItem::CreateGlue());
}


void
SettingsWindow::_Show()
{
	for (size_t i = 0; i < B_COUNT_OF(kBoxes); i++) {
		fBoxes[i]->SetValue(fSettings.*kBoxes[i].value ? B_CONTROL_ON
			: B_CONTROL_OFF);
		if (kBoxes[i].page[0] == 'n'
			&& kBoxes[i].value != &Settings::notify) {
			fBoxes[i]->SetEnabled(fSettings.notify);
		}
	}
	_UpdateButtons();
}


void
SettingsWindow::_UpdateButtons()
{
	const char* const page = CurrentPage();
	const Settings factory;
	bool changed = false;
	bool different = false;
	for (size_t i = 0; page != NULL && i < B_COUNT_OF(kBoxes); i++) {
		if (strcmp(kBoxes[i].page, page) != 0)
			continue;
		const bool value = fSettings.*kBoxes[i].value;
		changed |= value != fOriginal.*kBoxes[i].value;
		different |= value != factory.*kBoxes[i].value;
	}
	SetRevertEnabled(changed);
	SetDefaultsEnabled(different);
}


void
SettingsWindow::_Changed()
{
	BMessage changed(kMsgSettingsChanged);
	fSettings.Write(&changed);
	fMain.SendMessage(&changed);
	_Show();
}


void
SettingsWindow::Revert()
{
	for (size_t i = 0; i < B_COUNT_OF(kBoxes); i++) {
		if (strcmp(kBoxes[i].page, CurrentPage()) == 0)
			fSettings.*kBoxes[i].value = fOriginal.*kBoxes[i].value;
	}
	_Changed();
}


void
SettingsWindow::Defaults()
{
	const Settings factory;
	for (size_t i = 0; i < B_COUNT_OF(kBoxes); i++) {
		if (strcmp(kBoxes[i].page, CurrentPage()) == 0)
			fSettings.*kBoxes[i].value = factory.*kBoxes[i].value;
	}
	_Changed();
}


void
SettingsWindow::PageSelected(const char* id)
{
	_UpdateButtons();
}


BBitmap*
SettingsWindow::PageIcon(const char* id, float side)
{
	const BBitmap* const bitmap = icon(strcmp(id, "accounts") == 0
		? ICON_PERSON : strcmp(id, "notifications") == 0
		? ICON_NOTIFICATIONS : ICON_LIST, side);
	return bitmap != NULL ? new BBitmap(*bitmap) : NULL;
}


void
SettingsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgBox:
		{
			const int32 index = message->GetInt32("index", -1);
			if (index < 0 || index >= (int32)B_COUNT_OF(kBoxes))
				break;
			fSettings.*kBoxes[index].value
				= fBoxes[index]->Value() == B_CONTROL_ON;
			_Changed();
			break;
		}
		case kMsgSettingsChanged:
			fSettings.Read(*message);
			_Show();
			break;
		case B_NODE_MONITOR:
			_FillAccounts();
			break;
		default:
			BSettingsWindow::MessageReceived(message);
			break;
	}
}
