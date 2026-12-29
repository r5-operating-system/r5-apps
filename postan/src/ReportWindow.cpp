/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Tells the people of the server about a post or a person.
 */


#include "ReportWindow.h"

#include <Button.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <RadioButton.h>
#include <ScrollView.h>
#include <StringView.h>
#include <TextView.h>

#include <AccentButton.h>
#include <ChromeView.h>
#include <Note.h>

#include "WindowParts.h"
#include "Words.h"


using namespace BAppearanceKit;


enum {
	kMsgReason = 'rpre',
	kMsgSend = 'rpse'
};

static const struct {
	const char*	label;
	const char*	category;
} kReasons[] = { { "reportSpam", "spam" }, { "reportLegal", "legal" },
	{ "reportOther", "other" } };
	// "I don't like it" is no report for the server, and a broken rule needs
	// the list of rules of that server


ReportWindow::ReportWindow(BWindow* main, const BString& account,
	const BString& server, const PersonRef& person, const PostRef& post)
	:
	SideWindow(main, word_with("report", "name", person->user)),
	fAccount(account),
	fPerson(person->id),
	fPost(post != NULL ? post->id : BString()),
	fForward(NULL),
	fCourier(this)
{
	BStringView* const title = make_label("title", word("reportTitle"));
	title->SetFont(be_bold_font);
	BGroupLayout* const content = Content()->GroupLayout();
	content->AddView(title);
	content->AddView(make_label("hint", word("reportHint")));
	for (size_t i = 0; i < B_COUNT_OF(kReasons); i++) {
		fReasons[i] = new BRadioButton(kReasons[i].category,
			word(kReasons[i].label), new BMessage(kMsgReason));
		content->AddView(fReasons[i]);
	}
	content->AddView(make_label("comment label", word("reportComment")));
	fComment = new BTextView("comment");
	fComment->SetStylable(false);
	fComment->SetMaxBytes(4000);
	BScrollView* const scroll = new BScrollView("comment scroll", fComment, 0,
		false, true, B_FANCY_BORDER);
	scroll->SetExplicitMinSize(BSize(px(380), px(90)));
	content->AddView(scroll);
	const int32 at = person->address.FindLast('@');
	const BString host(at >= 0 ? person->address.String() + at + 1 : "");
	if (!host.IsEmpty() && host != server) {
		fForward = new BCheckBox("forward", word_with("reportForward",
			"target", host), NULL);
		content->AddView(fForward);
	}
	fError = new BNote("");
	fError->SetKind(B_NOTE_ERROR);
	content->AddView(fError);
	fError->Hide();
	fSend = new BAccentButton("send", word("reportSend"),
		new BMessage(kMsgSend));
	fSend->SetEnabled(false);
	BLayoutBuilder::Group<>(content)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(new BButton("cancel", word("cancel"),
				new BMessage(B_QUIT_REQUESTED)))
			.Add(fSend)
		.End();
	fReasons[0]->MakeFocus(true);
	Place();
}


void
ReportWindow::_Send()
{
	const char* category = "other";
	for (size_t i = 0; i < B_COUNT_OF(kReasons); i++) {
		if (fReasons[i]->Value() == B_CONTROL_ON)
			category = kReasons[i].category;
	}
	JsonText body;
	body.Add("account_id", fPerson);
	if (!fPost.IsEmpty())
		body.Add("status_ids", std::vector<BString>(1, fPost));
	body.Add("comment", fComment->Text());
	body.Add("category", category);
	body.Add("forward", fForward != NULL
		&& fForward->Value() == B_CONTROL_ON);
	const BString text = body.Finish();
	const BString account(fAccount);
	fSend->SetEnabled(false);
	fCourier.Do([this, account, text](int32* cancelled) -> Finish {
		const Answer answer = change(account, "POST", "/api/v1/reports",
			cancelled, text);
		return [this, answer] {
			if (answer.IsOk()) {
				PostMessage(B_QUIT_REQUESTED);
				return;
			}
			BString error = error_text(answer);
			fError->SetText(error.IsEmpty() ? word("networkError")
				: error.String());
			if (fError->IsHidden(fError))
				fError->Show();
			fSend->SetEnabled(true);
		};
	});
}


void
ReportWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCourier:
			Courier::Arrived(message);
			break;
		case kMsgReason:
			fSend->SetEnabled(true);
			break;
		case kMsgSend:
			_Send();
			break;
		default:
			SideWindow::MessageReceived(message);
			break;
	}
}
