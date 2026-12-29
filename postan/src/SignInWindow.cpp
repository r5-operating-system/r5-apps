/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Signing in.
 */


#include "SignInWindow.h"

#include <BarberPole.h>
#include <Button.h>
#include <Catalog.h>
#include <Invoker.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <TextView.h>

#include <AccentButton.h>
#include <ChromeView.h>
#include <Note.h>
#include <OnlineAccounts.h>
#include <R5IconView.h>
#include <TextField.h>

#include <string.h>

#include "Checks.h"
#include "Postan.h"
#include "WindowParts.h"
#include "Words.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SignInWindow"


using namespace BAppearanceKit;
using namespace BOnlineKit;


enum {
	kMsgLeft = 'sile',
	kMsgLogin = 'silo',
	kMsgAgain = 'siag',
	kMsgText = 'site',
	kMsgEnded = 'sien'
};


static status_t
delete_thread(void* data)
{
	delete static_cast<BServerSignInRequest*>(data);
	return B_OK;
}


// It may wait for the network, and a window does not.
static void
delete_request(BServerSignInRequest* request)
{
	if (request == NULL)
		return;
	request->Cancel();
	const thread_id thread = spawn_thread(delete_thread, "end sign in",
		B_NORMAL_PRIORITY, request);
	if (thread < 0 || resume_thread(thread) != B_OK)
		delete request;
}


SignInWindow::SignInWindow(BWindow* main, const char* account,
	const char* server)
	:
	SideWindow(main, kAppName),
	fAccount(account),
	fServer(server),
	fState(STATE_SERVER),
	fTry(0),
	fRequest(NULL)
{
	fIcon = new BIconView("icon", icon(ICON_LOGIN, px(48)));
	fTitle = make_label("title", "");
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 1.5f);
	fTitle->SetFont(&font);
	fSubtitle = make_label("subtitle", "");
	fLabel = new BStringView("label", "");
	fField = new BTextField("field");
	fField->SetCompact(true);
	fField->SetModificationMessage(new BMessage(kMsgText));
	fPole = new BarberPole("waiting");
	fPole->SetExplicitSize(BSize(px(150), px(12)));
	fHint = make_label("hint", "");
	fError = new BNote("");
	fError->SetKind(B_NOTE_ERROR);
	fLeft = new BButton("left", "", new BMessage(kMsgLeft));
	fCancel = new BButton("cancel", word("cancel"),
		new BMessage(B_QUIT_REQUESTED));
	fAgain = new BButton("again", B_TRANSLATE("Open again"),
		new BMessage(kMsgAgain));
	fLogin = new BAccentButton("login", word("login"),
		new BMessage(kMsgLogin));

	Content()->SetExplicitMinSize(BSize(px(430), px(262)));
	BLayoutBuilder::Group<>(Content()->GroupLayout())
		.AddGroup(B_HORIZONTAL, px(12))
			.Add(fIcon)
			.AddGroup(B_VERTICAL, 0)
				.Add(fTitle)
				.Add(fSubtitle)
			.End()
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fLabel)
			.Add(fField)
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fPole)
			.AddGlue()
		.End()
		.Add(fHint)
		.Add(fError)
		.AddGlue()
		.AddGroup(B_HORIZONTAL)
			.Add(fLeft)
			.AddGlue()
			.Add(fCancel)
			.Add(fAgain)
			.Add(fLogin)
		.End();
	SetDefaultButton(fLogin);
	fError->Hide();
	fPole->Hide();
	if (!fServer.IsEmpty())
		fField->SetText(fServer);
	_Show(STATE_SERVER);
	Place();
	if (!fAccount.IsEmpty()) {
		// the server is known already
		PostMessage(kMsgLogin);
	}
}


SignInWindow::~SignInWindow()
{
	delete_request(fRequest);
}


void
SignInWindow::_Show(state state)
{
	fState = state;
	const bool server = state == STATE_SERVER;
	const bool browser = state == STATE_BROWSER;
	BString subtitle;
	if (server) {
		fIcon->SetIcon(icon(ICON_LOGIN, px(48)));
		fTitle->SetText(word("login"));
		subtitle = B_TRANSLATE("Use your Mastodon account");
		fLabel->SetText(B_TRANSLATE("Server:"));
		fHint->SetText(B_TRANSLATE("The part after the last @ in your "
			"address."));
		fLeft->SetLabel(word("createAccount"));
	} else if (browser) {
		fIcon->SetIcon(icon(ICON_BROWSER, px(48)));
		fTitle->SetText(B_TRANSLATE("Continue in your browser"));
		subtitle = B_TRANSLATE("Sign in to %server% there");
		fHint->SetText(B_TRANSLATE("This window continues by itself when you "
			"are done."));
		fLeft->SetLabel(B_TRANSLATE("Enter a code" B_UTF8_ELLIPSIS));
	} else {
		fIcon->SetIcon(icon(ICON_CODE, px(48)));
		fTitle->SetText(B_TRANSLATE("Enter the code"));
		subtitle = B_TRANSLATE("%server% shows it after you sign in");
		fLabel->SetText(B_TRANSLATE("Code:"));
		fField->SetText("");
	}
	subtitle.ReplaceAll("%server%", fServer);
	fSubtitle->SetText(subtitle);
	show_view(fLabel, !browser);
	show_view(fField, !browser);
	show_view(fHint, state != STATE_CODE);
	show_view(fLeft, state != STATE_CODE && (browser || fAccount.IsEmpty()));
	show_view(fAgain, browser);
	show_view(fLogin, !browser);
	if (browser == fPole->IsHidden(fPole)) {
		show_view(fPole, browser);
		if (browser)
			fPole->Start();
		else
			fPole->Stop();
	}
	fField->SetEnabled(!server || fAccount.IsEmpty());
	if (!browser)
		fField->MakeFocus(true);
	PostMessage(kMsgText);
}


void
SignInWindow::_ShowError(const char* text)
{
	const bool show = text != NULL;
	if (show)
		fError->SetText(text);
	show_view(fError, show);
	show_view(fHint, !show && fState != STATE_CODE);
	if (fState == STATE_SERVER)
		fIcon->SetIcon(icon(show ? ICON_NOT_FOUND : ICON_LOGIN, px(48)));
}


void
SignInWindow::_Stop()
{
	fTry++;
	delete_request(fRequest);
	fRequest = NULL;
}


void
SignInWindow::_Start()
{
	_Stop();
	_ShowError(NULL);
	const BString entered(fField->Text());
	if (fState == STATE_SERVER && fAccount.IsEmpty()
		&& r5_online_server_name(entered, &fServer) != B_OK) {
		fServer = clean_line(entered, 100);
		_Ended(B_SERVER_NOT_FOUND, NULL);
		return;
	}
	fRequest = new BServerSignInRequest(B_ONLINE_PROVIDER_MASTODON,
		fAccount.IsEmpty() ? fServer.String() : NULL,
		fAccount.IsEmpty() ? NULL : fAccount.String());
	fRequest->SetApplication(kAppName, kWebsite);
	BMessage* const ended = new BMessage(kMsgEnded);
	ended->AddInt32("try", fTry);
	const status_t status = fRequest->Go(new BInvoker(ended, this));
	if (status != B_OK)
		_Ended(status, NULL);
	else
		_Show(STATE_BROWSER);
}


void
SignInWindow::_Ended(status_t status, const char* account)
{
	_Stop();
	if (status == B_OK) {
		BMessage done(kMsgSignedIn);
		done.AddString("account", account);
		Tell(done);
		PostMessage(B_QUIT_REQUESTED);
		return;
	}
	_Show(STATE_SERVER);
	BString text;
	switch (status) {
		case B_CANCELED:
			break;
		case B_SERVER_NOT_FOUND:
		case B_NOT_SUPPORTED:
		case B_BAD_VALUE:
			text = B_TRANSLATE("No Mastodon server found at %server%. Check "
				"the name.");
			text.ReplaceAll("%server%", fServer);
			break;
		case B_BUSY:
			text = B_TRANSLATE("The server is busy. Try again in a few "
				"minutes.");
			break;
		case B_NOT_ALLOWED:
			text = fAccount.IsEmpty()
				? B_TRANSLATE("The server did not let you in.")
				: B_TRANSLATE("The server did not let you in, or you signed "
					"in with another account.");
			break;
		case B_TIMED_OUT:
			text = B_TRANSLATE("It took too long. Try again.");
			break;
		default:
			text = B_TRANSLATE("Signing in did not work: %error%");
			text.ReplaceAll("%error%", strerror(status));
			break;
	}
	_ShowError(text.IsEmpty() ? NULL : text.String());
}


void
SignInWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgText:
		{
			BString text(fField->Text());
			text.Trim();
			fLogin->SetEnabled(!text.IsEmpty());
			break;
		}
		case kMsgLogin:
			if (fState == STATE_SERVER)
				_Start();
			else if (fState == STATE_CODE && fRequest != NULL) {
				if (fRequest->SetCode(fField->Text()) == B_OK) {
					_ShowError(NULL);
					fLogin->SetEnabled(false);
				} else {
					_ShowError(B_TRANSLATE("That is not a code of the "
						"server."));
				}
			}
			break;
		case kMsgLeft:
			if (fState == STATE_BROWSER && fRequest != NULL) {
				if (fRequest->ShowCode() == B_OK)
					_Show(STATE_CODE);
			} else if (r5_online_server_name(fField->Text(), &fServer)
					== B_OK) {
				open_address(BString("https://") << fServer << "/auth/sign_up");
			} else {
				open_address("https://joinmastodon.org/servers");
			}
			break;
		case kMsgAgain:
			_Start();
			break;
		case kMsgEnded:
			if (message->GetInt32("try", -1) == fTry) {
				_Ended(message->GetInt32("status", B_ERROR),
					message->GetString("account id", ""));
			}
			break;
		default:
			SideWindow::MessageReceived(message);
			break;
	}
}
