/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of a new post, or of one that is changed.
 */


#include "ComposeWindow.h"

#include <Alert.h>
#include <Catalog.h>
#include <Invoker.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <TextView.h>

#include <ChromeView.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include "AppParts.h"
#include "Icons.h"
#include "Postan.h"
#include "WindowParts.h"
#include "Words.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ComposeWindow"


using namespace BAppearanceKit;


enum {
	kMsgAccount = 'cwac',
	kMsgImage = 'cwim',
	kMsgWarning = 'cwwa',
	kMsgPublish = 'cwpu',
	kMsgDiscard = 'cwdi'
};


ComposeWindow::ComposeWindow(BWindow* main,
	const std::vector<AccountRef>& accounts, const AccountRef& account)
	:
	BWindow(BRect(0, 0, 10, 10), word("compose"), B_DOCUMENT_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
	fMain(main),
	fAsking(false),
	fDiscard(false),
	fPictures(this, [this] { _ShowAccount(); })
{
	for (size_t i = 0; i < accounts.size(); i++) {
		const AccountRef copy = std::make_shared<Account>(*accounts[i]);
		fAccounts.push_back(copy);
		if (accounts[i] == account)
			fAccount = copy;
	}

	fMenuBar = new BChromeMenuBar("menu bar");
	fMenuBar->SetBorders(0);
	BMenu* menu = new BMenu(B_TRANSLATE("File"));
	menu->AddItem(new BMenuItem(word("publish"), new BMessage(kMsgPublish)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Close"),
		new BMessage(B_QUIT_REQUESTED), 'W'));
	fMenuBar->AddItem(menu);
	menu = new BMenu(B_TRANSLATE("Edit"));
	menu->AddItem(fUndo = new BMenuItem(B_TRANSLATE("Undo"),
		new BMessage(B_UNDO), 'Z'));
	menu->AddItem(fRedo = new BMenuItem(B_TRANSLATE("Redo"),
		new BMessage(B_UNDO), 'Z', B_SHIFT_KEY));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Cut"), new BMessage(B_CUT),
		'X'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Copy"), new BMessage(B_COPY),
		'C'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Paste"), new BMessage(B_PASTE),
		'V'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Select all"),
		new BMessage(B_SELECT_ALL), 'A'));
	target_focus(menu, this);
	fMenuBar->AddItem(menu);
	menu = new BMenu(B_TRANSLATE("Post"));
	menu->AddItem(new BMenuItem(word("media"), new BMessage(kMsgImage)));
	menu->AddItem(fWarningItem = new BMenuItem(word("warning"),
		new BMessage(kMsgWarning)));
	fMenuBar->AddItem(menu);

	fToolBar = new BChromeView("toolbar", B_HORIZONTAL, px(4),
		B_CHROME_EDGE_BOTTOM);
	fToolBar->GroupLayout()->SetInsets(px(8), px(3), px(8), px(5));
	fImageButton = new BToolButton("image", "", new BMessage(kMsgImage));
	fImageButton->SetToolTip(word("media"));
	fWarningButton = new BToolButton("warning", "",
		new BMessage(kMsgWarning));
	fWarningButton->SetToggle(true);
	fWarningButton->SetToolTip(word("warning"));
	BLayoutBuilder::Group<>(fToolBar->GroupLayout())
		.Add(fImageButton)
		.Add(fWarningButton)
		.AddGlue();
	_UpdateIcons();

	BPopUpMenu* const choices = new BPopUpMenu("account", true, false);
	for (size_t i = 0; i < fAccounts.size(); i++) {
		BMessage* const message = new BMessage(kMsgAccount);
		message->AddInt32("index", i);
		choices->AddItem(new IconMenuItem(BString(fAccounts[i]->name) << ", "
			<< fAccounts[i]->server, message, ICON_PERSON));
	}
	fAccountField = new IconMenuField("account",
		B_TRANSLATE("Account:"), choices);

	fView = new ComposeView(false);
	fView->SetFinished([this](const PostRef& post) {
		BMessage posted(kMsgPosted);
		posted.AddString("account", fView->CurrentAccount()->id);
		if (post != NULL)
			posted.AddString("post", post->id);
		fMain.SendMessage(&posted);
		fDiscard = true;
		PostMessage(B_QUIT_REQUESTED);
	});
	BChromeView* const page = new BChromeView("page", B_VERTICAL, px(8));
	page->GroupLayout()->SetInsets(px(15), px(12), px(15), px(12));
	IconMenuField* const visibility = fView->VisibilityField();
	BLayoutBuilder::Group<>(page->GroupLayout())
		.AddGrid(px(8), px(8))
			.Add(fAccountField->CreateLabelLayoutItem(), 0, 0)
			.AddGroup(B_HORIZONTAL, 0, 1, 0)
				.Add(fAccountField->CreateMenuBarLayoutItem())
				.AddGlue()
			.End()
			.Add(visibility->CreateLabelLayoutItem(), 0, 1)
			.AddGroup(B_HORIZONTAL, 0, 1, 1)
				.Add(visibility->CreateMenuBarLayoutItem())
				.AddGlue()
			.End()
		.End()
		.Add(fView, 1);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar)
		.Add(fToolBar)
		.Add(page, 1);

	choices->SetTargetForItems(this);
	fView->SetAccount(fAccount);
	_ShowAccount();
	ResizeTo(px(560), px(480));
	CenterIn(main->Frame());
	MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
	fView->FocusText();
}


void
ComposeWindow::KeepAccount()
{
	fAccountField->SetEnabled(false);
}


void
ComposeWindow::Show()
{
	BWindow::Show();
	if (Lock()) {
		BView* const page = FindView("page");
		BView* const parts[] = { fMenuBar, fToolBar, page };
		show_glass(this, parts, 3);
		Unlock();
	}
}


void
ComposeWindow::_UpdateIcons()
{
	fImageButton->SetIcon(icon(ICON_IMAGE, px(20)),
		B_CREATE_DISABLED_ICON_BITMAPS);
	fWarningButton->SetIcon(icon(ICON_WARNING, px(20)),
		B_CREATE_DISABLED_ICON_BITMAPS);
}


void
ComposeWindow::ScreenChanged(BRect frame, color_space space)
{
	BWindow::ScreenChanged(frame, space);
	_UpdateIcons();
}


void
ComposeWindow::_ShowAccount()
{
	for (size_t i = 0; i < fAccounts.size(); i++) {
		const AccountRef& account = fAccounts[i];
		PictureRef picture;
		if (account->me != NULL) {
			picture = fPictures.Person(account->me->picture,
				account->serverAddress, px(16));
		}
		IconMenuItem* const item = static_cast<IconMenuItem*>(
			fAccountField->Choices()->ItemAt(i));
		item->SetPicture(picture);
		if (account == fAccount) {
			item->SetMarked(true);
			fAccountField->Set(item->Label(), ICON_PERSON, picture);
		}
	}
}


void
ComposeWindow::MenusBeginning()
{
	fWarningItem->SetMarked(fView->HasWarning());
	BTextView* const text = dynamic_cast<BTextView*>(CurrentFocus());
	bool redo = false;
	const undo_state state = text != NULL ? text->UndoState(&redo)
		: B_UNDO_UNAVAILABLE;
	fUndo->SetEnabled(state != B_UNDO_UNAVAILABLE && !redo);
	fRedo->SetEnabled(state != B_UNDO_UNAVAILABLE && redo);
}


void
ComposeWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	BWindow::DispatchMessage(message, handler);
	if (message->what == B_COLORS_UPDATED && handler == this)
		_UpdateIcons();
}


void
ComposeWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCourier:
			Courier::Arrived(message);
			break;
		case kMsgAccount:
		{
			const int32 index = message->GetInt32("index", -1);
			if (index < 0 || index >= (int32)fAccounts.size()
				|| fView->IsBusy()) {
				break;
			}
			fAccount = fAccounts[index];
			fView->SetAccount(fAccount);
			_ShowAccount();
			break;
		}
		case kMsgImage:
			fView->ChooseFiles();
			break;
		case kMsgWarning:
			fView->ToggleWarning();
			fWarningButton->SetValue(fView->HasWarning() ? B_CONTROL_ON
				: B_CONTROL_OFF);
			break;
		case kMsgPublish:
			fView->Publish();
			break;
		case B_SIMPLE_DATA:
			fView->MessageReceived(message);
			break;
		case kMsgDiscard:
			fAsking = false;
			if (message->GetInt32("which", 0) == 0) {
				fDiscard = true;
				PostMessage(B_QUIT_REQUESTED);
			}
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
ComposeWindow::QuitRequested()
{
	if (fDiscard)
		return true;
	// Nobody would know whether it was placed.
	if (fView->IsBusy())
		return false;
	if (!fView->HasText())
		return true;
	Activate();
	if (fAsking)
		return false;
	fAsking = true;
	BAlert* const alert = new BAlert(word("discardTitle"),
		BString(word("discardTitle")) << "\n\n" << word("discardBody"),
		word("deleteDraft"), word("keepDraft"), NULL, B_WIDTH_AS_USUAL,
		B_WARNING_ALERT);
	alert->SetShortcut(1, B_ESCAPE);
	alert->Go(new BInvoker(new BMessage(kMsgDiscard), this));
	return false;
}
