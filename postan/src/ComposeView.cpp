/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Where a post is written.
 */


#include "ComposeView.h"

#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <LayoutUtils.h>
#include <Locale.h>
#include <MessageFilter.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <StringView.h>
#include <Window.h>

#include <AccentButton.h>
#include <ChromeView.h>
#include <Note.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <RichTextView.h>
#include <TextField.h>
#include <Themes.h>
#include <ToolButton.h>

#include <math.h>

#include <algorithm>

#include "AppParts.h"
#include "Checks.h"
#include "Icons.h"
#include "Pictures.h"
#include "WindowParts.h"
#include "Words.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ComposeView"


using namespace BAppearanceKit;


enum {
	kMsgExpand = 'cvex',
	kMsgImage = 'cvim',
	kMsgFiles = 'cvfi',
	kMsgWarning = 'cvwa',
	kMsgWarningText = 'cvwt',
	kMsgVisibility = 'cvvi',
	kMsgHide = 'cvhi',
	kMsgPublish = 'cvpu',
	kMsgDescription = 'cvde'
};

static const off_t kLargestThumbnail = 32 * 1024 * 1024;


// #pragma mark - MediaStrip


// The pictures of the post, as cards. A click is for the text about it, the
// cross takes it off.
class MediaStrip : public BView {
public:
								MediaStrip(ComposeView* owner);

			void				Changed();

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 count);
	virtual	void				MakeFocus(bool focus = true);
	virtual	void				FrameResized(float width, float height);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			BRect				_Card(int32 index) const;
			BRect				_Cross(int32 index) const;
			int32				_Count() const;

			ComposeView*		fOwner;
			int32				fFocused;
};


MediaStrip::MediaStrip(ComposeView* owner)
	:
	BView("media", B_WILL_DRAW | B_NAVIGABLE | B_FRAME_EVENTS
		| B_FULL_UPDATE_ON_RESIZE | B_SUPPORTS_LAYOUT),
	fOwner(owner),
	fFocused(0)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


int32
MediaStrip::_Count() const
{
	return fOwner->fDraft.media.size();
}


BRect
MediaStrip::_Card(int32 index) const
{
	const float gap = px(8);
	const float width = std::min(px(226),
		floorf((Bounds().Width() + 1 - gap) / 2));
	const float left = (index % 2) * (width + gap);
	const float top = (index / 2) * (px(60) + gap);
	return BRect(left, top, left + width - 1, top + px(60) - 1);
}


BRect
MediaStrip::_Cross(int32 index) const
{
	const BRect card = _Card(index);
	return BRect(card.right - px(22), card.top + px(4), card.right - px(5),
		card.top + px(21));
}


void
MediaStrip::Changed()
{
	fFocused = std::max(std::min(fFocused, _Count() - 1), (int32)0);
	InvalidateLayout();
	Invalidate();
}


BSize
MediaStrip::MinSize()
{
	const int32 rows = (_Count() + 1) / 2;
	return BLayoutUtils::ComposeSize(ExplicitMinSize(), BSize(px(240),
		std::max(rows * px(68) - px(8) - 1, 0.0f)));
}


BSize
MediaStrip::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, MinSize().height));
}


BSize
MediaStrip::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
		BSize(px(460), MinSize().height));
}


void
MediaStrip::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	Invalidate();
}


void
MediaStrip::Draw(BRect updateRect)
{
	const rgb_color background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	const rgb_color text = ui_color(B_DOCUMENT_TEXT_COLOR);
	const float radius = theme_corner_radius(B_THEME_CORNER_CARD);
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 11 / 12);
	for (int32 i = 0; i < _Count(); i++) {
		const DraftMedia& media = fOwner->fDraft.media[i];
		const BRect card = _Card(i);
		const bool focused = IsFocus() && i == fFocused;
		SetHighColor(focused ? keyboard_navigation_color()
			: mix_color(background, text, 48));
		r5_fill_round_rect(this, card, radius, radius);
		const float line = focused ? 2 : 1;
		SetHighColor(background);
		r5_fill_round_rect(this, card.InsetByCopy(line, line),
			std::max(radius - line, 0.0f), std::max(radius - line, 0.0f));
		BRect place(card.left + px(8), card.top + px(8), 0, 0);
		place.right = place.left + px(58) - 1;
		place.bottom = place.top + px(44) - 1;
		const std::map<BString, std::shared_ptr<BBitmap>>::const_iterator
			found = fOwner->fThumbnails.find(media.path);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		if (found != fOwner->fThumbnails.end() && found->second != NULL) {
			BRect source = found->second->Bounds();
			const float wanted = px(58) / px(44);
			const float width = source.Width() + 1;
			const float height = source.Height() + 1;
			if (width / height > wanted)
				source.InsetBy(floorf((width - height * wanted) / 2), 0);
			else
				source.InsetBy(0, floorf((height - width / wanted) / 2));
			DrawBitmap(found->second.get(), source, place,
				B_FILTER_BITMAP_BILINEAR);
		} else {
			const BBitmap* const bitmap = icon(ICON_IMAGE, px(32));
			if (bitmap != NULL) {
				DrawBitmap(bitmap, BPoint(place.left + px(13),
					place.top + px(6)));
			}
		}
		SetDrawingMode(B_OP_OVER);
		SetLowColor(background);
		const float left = place.right + px(10);
		const float room = card.right - px(24) - left;
		BString name(media.name);
		BFont bold(be_bold_font);
		bold.SetSize(be_plain_font->Size());
		bold.TruncateString(&name, B_TRUNCATE_MIDDLE, room);
		SetFont(&bold);
		SetHighColor(text);
		DrawString(name, BPoint(left, card.top + px(27)));
		BString state;
		if (!media.error.IsEmpty())
			state = media.error;
		else if (media.id.IsEmpty())
			state = B_TRANSLATE("Sending…");
		else
			state = media.description.IsEmpty() ? word("altTitle")
				: word("alt");
		small.TruncateString(&state, B_TRUNCATE_END, room + px(18));
		SetFont(&small);
		SetHighColor(!media.error.IsEmpty() ? ui_color(B_FAILURE_COLOR)
			: media.id.IsEmpty() || !media.description.IsEmpty()
				? mix_color(background, text, 168)
				: ui_color(B_LINK_TEXT_COLOR));
		DrawString(state, BPoint(left, card.top + px(43)));
		if (!fOwner->fBusy) {
			r5_glyph_draw(this, R5_GLYPH_CROSS, _Cross(i).InsetByCopy(px(2),
				px(2)), mix_color(background, text, 168));
		}
	}
}


void
MediaStrip::MakeFocus(bool focus)
{
	BView::MakeFocus(focus);
	Invalidate();
}


void
MediaStrip::MouseDown(BPoint where)
{
	if (fOwner->fBusy)
		return;
	for (int32 i = 0; i < _Count(); i++) {
		if (!_Card(i).Contains(where))
			continue;
		fFocused = i;
		MakeFocus(true);
		if (_Cross(i).Contains(where))
			fOwner->_RemoveMedia(i);
		else
			fOwner->_EditDescription(i);
		return;
	}
}


void
MediaStrip::KeyDown(const char* bytes, int32 count)
{
	if (_Count() == 0 || fOwner->fBusy) {
		BView::KeyDown(bytes, count);
		return;
	}
	switch (bytes[0]) {
		case B_LEFT_ARROW:
		case B_UP_ARROW:
			fFocused = std::max(fFocused - 1, (int32)0);
			Invalidate();
			break;
		case B_RIGHT_ARROW:
		case B_DOWN_ARROW:
			fFocused = std::min(fFocused + 1, _Count() - 1);
			Invalidate();
			break;
		case B_ENTER:
		case B_SPACE:
			fOwner->_EditDescription(fFocused);
			break;
		case B_DELETE:
		case B_BACKSPACE:
			fOwner->_RemoveMedia(fFocused);
			break;
		default:
			BView::KeyDown(bytes, count);
			break;
	}
}


// #pragma mark - AltTextWindow


// Asks for the text about a picture. The answer goes to the view.
class AltTextWindow : public SideWindow {
public:
								AltTextWindow(BWindow* main,
									const BMessenger& target,
									const BString& draft,
									const DraftMedia& media,
									const std::shared_ptr<BBitmap>& picture,
									int32 most);

	virtual	void				MessageReceived(BMessage* message);

private:
			BMessenger			fTarget;
			BString				fDraft;
				// which one, as in kept_name()
			BString				fPath;
			int32				fMost;
			BRichTextView*		fText;
			BStringView*		fCounter;
			BAccentButton*		fDone;
			std::shared_ptr<BBitmap> fPicture;
};


class PictureView : public BView {
public:
	PictureView(const std::shared_ptr<BBitmap>& picture)
		:
		BView("picture", B_WILL_DRAW | B_SUPPORTS_LAYOUT),
		fPicture(picture)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitSize(BSize(px(370) - 1, px(196) - 1));
	}

	virtual void Draw(BRect updateRect)
	{
		if (fPicture == NULL) {
			const BBitmap* const bitmap = icon(ICON_IMAGE, px(48));
			if (bitmap == NULL)
				return;
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(bitmap, BPoint(px(161), px(74)));
			return;
		}
		// whole: the person describes all of it
		const BRect bounds = Bounds();
		const BRect source = fPicture->Bounds();
		const float scale = std::min((bounds.Width() + 1)
			/ (source.Width() + 1), (bounds.Height() + 1)
			/ (source.Height() + 1));
		const float width = floorf((source.Width() + 1) * scale);
		const float height = floorf((source.Height() + 1) * scale);
		BRect frame(0, 0, width - 1, height - 1);
		frame.OffsetBy(floorf((bounds.Width() + 1 - width) / 2),
			floorf((bounds.Height() + 1 - height) / 2));
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(fPicture.get(), source, frame, B_FILTER_BITMAP_BILINEAR);
	}

private:
	std::shared_ptr<BBitmap> fPicture;
};


AltTextWindow::AltTextWindow(BWindow* main, const BMessenger& target,
	const BString& draft, const DraftMedia& media,
	const std::shared_ptr<BBitmap>& picture, int32 most)
	:
	SideWindow(main, word("altTitle")),
	fTarget(target),
	fDraft(draft),
	fPath(media.path),
	fMost(most)
{
	fText = new BRichTextView("text");
	fText->SetWordWrap(true);
	fText->SetInsets(px(6), px(5), px(6), px(5));
	fText->SetSpellChecking(true);
	fText->SetText(media.description);
	BScrollView* const scroll = new BScrollView("text scroll", fText, 0,
		false, true, B_FANCY_BORDER);
	scroll->SetExplicitMinSize(BSize(px(370), px(138)));
	fCounter = new BStringView("counter", "");
	fDone = new BAccentButton("done", word("done"), new BMessage(B_OK));
	BButton* const cancel = new BButton("cancel", word("cancel"),
		new BMessage(B_QUIT_REQUESTED));
	const bool sound = media.type.StartsWith("audio/");
	BLayoutBuilder::Group<>(Content()->GroupLayout())
		.Add(new PictureView(picture))
		.Add(make_label("hint", word(sound ? "altHintSound" : "altHint")))
		.Add(scroll)
		.AddGroup(B_HORIZONTAL)
			.Add(fCounter)
			.AddGlue()
			.Add(cancel)
			.Add(fDone)
		.End();
	fText->StartWatching(this, B_RICH_TEXT_CHANGED);
	fText->MakeFocus(true);
	PostMessage(B_RICH_TEXT_CHANGED);
	Place();
}


void
AltTextWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case B_OBSERVER_NOTICE_CHANGE:
		case B_RICH_TEXT_CHANGED:
		{
			const int32 count = BString(fText->Text()).CountChars();
			BString text;
			text << count << '/' << fMost;
			fCounter->SetText(text);
			fDone->SetEnabled(count <= fMost);
			break;
		}
		case B_OK:
		{
			BMessage answer(kMsgDescription);
			answer.AddString("draft", fDraft);
			answer.AddString("path", fPath);
			answer.AddString("text", fText->Text());
			fTarget.SendMessage(&answer);
			PostMessage(B_QUIT_REQUESTED);
			break;
		}
		default:
			SideWindow::MessageReceived(message);
			break;
	}
}


// #pragma mark - ComposeView


// A click or a key in the one line that stands for the whole bar.
static filter_result
expand_filter(BMessage* message, BHandler** target, BMessageFilter* filter)
{
	if (message->what == B_KEY_DOWN) {
		const char first = message->GetString("bytes", "")[0];
		if (first == B_TAB || first == B_ESCAPE)
			return B_DISPATCH_MESSAGE;
	}
	BView* view = dynamic_cast<BView*>(*target);
	while (view != NULL && dynamic_cast<ComposeView*>(view) == NULL)
		view = view->Parent();
	if (view == NULL)
		return B_DISPATCH_MESSAGE;
	static_cast<ComposeView*>(view)->Expand();
	return B_SKIP_MESSAGE;
}


static filter_result
publish_filter(BMessage* message, BHandler** target, BMessageFilter* filter)
{
	if (message->GetString("bytes", "")[0] != B_ENTER
		|| (message->GetInt32("modifiers", 0) & B_COMMAND_KEY) == 0) {
		return B_DISPATCH_MESSAGE;
	}
	BView* view = dynamic_cast<BView*>(*target);
	while (view != NULL && dynamic_cast<ComposeView*>(view) == NULL)
		view = view->Parent();
	if (view != NULL)
		static_cast<ComposeView*>(view)->Publish();
	return B_SKIP_MESSAGE;
}


ComposeView::ComposeView(bool bar)
	:
	BView("compose", B_WILL_DRAW | B_SUPPORTS_LAYOUT,
		new BGroupLayout(B_VERTICAL, px(8))),
	fBar(bar),
	fExpanded(!bar),
	fBusy(false),
	fShowWarning(false),
	fColoring(false),
	fKeepVisibility(false),
	fUploads(0),
	fCourier(this)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fPlaceholder = new BTextField("reply");
	fPlaceholder->TextView()->AddFilter(new BMessageFilter(B_KEY_DOWN,
		expand_filter));
	fPlaceholder->TextView()->AddFilter(new BMessageFilter(B_MOUSE_DOWN,
		expand_filter));
	fWarning = new BTextField("warning");
	fWarning->SetPlaceholder(word("warning"));
	fWarning->SetCompact(true);
	fWarning->SetModificationMessage(new BMessage(kMsgWarningText));
	fError = new BNote("");
	fError->SetKind(B_NOTE_ERROR);
	fText = new BRichTextView("text");
	fText->SetWordWrap(true);
	fText->SetInsets(px(7), px(6), px(7), px(6));
	fText->SetSpellChecking(true);
	fText->AddFilter(new BMessageFilter(B_KEY_DOWN, publish_filter));
	fText->StartWatching(this, B_RICH_TEXT_CHANGED);
	fScroll = new BScrollView("text scroll", fText, 0, false, true,
		B_FANCY_BORDER);
	fScroll->SetExplicitMinSize(BSize(px(240), px(bar ? 52 : 110)));
	if (bar)
		fScroll->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, px(110)));
	fStrip = new MediaStrip(this);
	fImageButton = new BToolButton("image", "", new BMessage(kMsgImage));
	fImageButton->SetToolTip(word("media"));
	fImageButton->SetIcon(icon(ICON_IMAGE, px(16)),
		B_CREATE_DISABLED_ICON_BITMAPS);
	fWarningButton = new BToolButton("warning button", "",
		new BMessage(kMsgWarning));
	fWarningButton->SetToggle(true);
	fWarningButton->SetToolTip(word("warning"));
	fWarningButton->SetIcon(icon(ICON_WARNING, px(16)),
		B_CREATE_DISABLED_ICON_BITMAPS);
	_BuildVisibilityMenu();
	fCounter = new BStringView("counter", "");
	fPublish = new BAccentButton("publish", word("publish"),
		new BMessage(kMsgPublish));

	BGroupView* const editor = new BGroupView(B_VERTICAL, px(8));
	fEditor = editor;
	BLayoutBuilder::Group<>(static_cast<BGroupLayout*>(GetLayout()))
		.Add(fPlaceholder)
		.Add(fEditor, 1);
	BLayoutBuilder::Group<> builder(editor);
	builder.Add(fWarning).Add(fScroll, 1).Add(fStrip).Add(fError);
	if (bar) {
		builder.AddGroup(B_HORIZONTAL, px(8))
			.Add(fImageButton)
			.Add(fWarningButton)
			.Add(fVisibility)
			.AddGlue()
			.Add(fCounter)
			.Add(fPublish)
		.End();
	} else {
		// the window has the buttons in its bar, and the menu above this
		builder.AddGroup(B_HORIZONTAL, px(8))
			.Add(fCounter)
			.AddGlue()
			.Add(fPublish)
		.End();
		fPlaceholder->Hide();
	}
	if (bar)
		fEditor->Hide();
	fWarning->Hide();
	fStrip->Hide();
	fError->Hide();
}


ComposeView::~ComposeView()
{
	if (!fBar) {
		delete fImageButton;
		delete fWarningButton;
	}
}


static const char*
visibility_label(post_visibility visibility)
{
	return word(visibility == VISIBLE_PUBLIC ? "public"
		: visibility == VISIBLE_UNLISTED ? "unlisted"
		: visibility == VISIBLE_FOLLOWERS ? "followersOnly" : "private");
}


void
ComposeView::_BuildVisibilityMenu()
{
	BPopUpMenu* const menu = new BPopUpMenu("visibility", false, false);
	const struct {
		const char*		label;
		icon_id			icon;
		post_visibility	visibility;
	} kItems[] = { { "public", ICON_GLOBE, VISIBLE_PUBLIC },
		{ "followersOnly", ICON_LOCK, VISIBLE_FOLLOWERS },
		{ "toMessage", ICON_MAIL, VISIBLE_DIRECT } };
	for (size_t i = 0; i < B_COUNT_OF(kItems); i++) {
		BMessage* const message = new BMessage(kMsgVisibility);
		message->AddInt32("visibility", kItems[i].visibility);
		if (i == 2) {
			menu->AddSeparatorItem();
			menu->AddItem(new IconMenuItem(word("hide"),
				new BMessage(kMsgHide), ICON_SEARCH, word("hideHint")));
			menu->AddSeparatorItem();
		}
		menu->AddItem(new IconMenuItem(word(kItems[i].label), message,
			kItems[i].icon));
	}
	fVisibility = new IconMenuField("visibility", fBar ? NULL
		: BString(word("visibility")).Append(":").String(), menu);
	fVisibility->SetToolTip(word("visibility"));
}


void
ComposeView::_UpdateVisibility()
{
	const bool hidden = fDraft.visibility == VISIBLE_UNLISTED;
	const bool isPublic = fDraft.visibility == VISIBLE_PUBLIC || hidden;
	BMenu* const menu = fVisibility->Choices();
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* const item = menu->ItemAt(i);
		if (item->Message() == NULL)
			continue;
		if (item->Message()->what == kMsgHide) {
			item->SetMarked(hidden);
			item->SetEnabled(isPublic);
			continue;
		}
		const int32 visibility = item->Message()->GetInt32("visibility", 0);
		item->SetMarked(visibility == VISIBLE_PUBLIC ? isPublic
			: visibility == fDraft.visibility);
	}
	const bool followers = fDraft.visibility == VISIBLE_FOLLOWERS;
	fVisibility->Set(visibility_label(fDraft.visibility), isPublic ? ICON_GLOBE
		: followers ? ICON_LOCK : ICON_MAIL);
	// who sees a post cannot be changed later
	fVisibility->SetEnabled(!fBusy && fDraft.edit.IsEmpty());
}


void
ComposeView::AttachedToWindow()
{
	BView::AttachedToWindow();
	fImageButton->SetTarget(this);
	fWarningButton->SetTarget(this);
	fWarning->SetTarget(this);
	fPublish->SetTarget(this);
	fVisibility->Choices()->SetTargetForItems(this);
	_UpdateVisibility();
	_TextChanged();
}


// #pragma mark - what it is about


static BString
kept_name(const Draft& draft)
{
	return BString(draft.account) << '/' << draft.replyTo;
}


void
ComposeView::SetAccount(const AccountRef& account)
{
	if (fBar) {
		// a reply stays at its account; SetReply() is next
		fAccount = account;
		return;
	}
	if (fAccount != NULL && account != NULL && fAccount->id == account->id)
		return;
	const bool first = fAccount == NULL;
	fAccount = account;
	if (account == NULL) {
		_Update();
		return;
	}
	const std::vector<DraftMedia> files = move_draft(&fDraft, account->id,
		account->me != NULL ? account->me->id : BString());
	if (first || !_HasText())
		_TakeDefaults();
	BString error;
	for (size_t i = 0; i < files.size(); i++) {
		entry_ref ref;
		if (get_ref_for_path(files[i].path, &ref) != B_OK) {
			error = strerror(B_ENTRY_NOT_FOUND);
			error << ": " << files[i].name;
		} else if (!AddFile(ref, files[i].description))
			error = fErrorText;
	}
	if (!files.empty())
		_ShowError(error);
	_Update();
}


// What the person chose at the server for new posts.
void
ComposeView::_TakeDefaults()
{
	if (fAccount == NULL)
		return;
	if (!fKeepVisibility)
		fDraft.visibility = fAccount->visibility;
	fDraft.sensitive = fAccount->sensitive;
	fDraft.language = fAccount->language;
}


void
ComposeView::SetText(const char* text)
{
	fText->SetText(text);
	fText->Select(fText->TextLength(), fText->TextLength());
	fStartText = text;
	_TextChanged();
}


void
ComposeView::SetVisibility(post_visibility visibility)
{
	fDraft.visibility = visibility;
	fKeepVisibility = true;
	_UpdateVisibility();
}


void
ComposeView::SetReply(const PostRef& post)
{
	if (fReply != NULL && fReply->id == post->id && fAccount != NULL
		&& fDraft.account == fAccount->id) {
		return;
	}
	_Keep();
	fBusy = false;
	Clear();
	if (fAccount != NULL) {
		fDraft.account = fAccount->id;
		fDraft.me = fAccount->me != NULL ? fAccount->me->id : BString();
		_TakeDefaults();
	}
	fReply = post;
	fDraft.replyTo = post->id;
	fDraft.visibility = std::max(post->visibility, fDraft.visibility);
	fPlaceholder->SetPlaceholder(word_with("replyingTo", "name",
		post->author->name));
	// everybody in the conversation, and not oneself
	const BString own = fAccount != NULL && fAccount->me != NULL
		? fAccount->me->id : BString();
	const BString host = fAccount != NULL ? fAccount->server : BString();
	BString text;
	const auto add = [&](const BString& address) {
		BString name(address);
		BString end("@");
		end << host;
		if (!host.IsEmpty() && name.EndsWith(end))
			name.Truncate(name.Length() - end.Length());
		BString part("@");
		part << name << ' ';
		if (text.FindFirst(part) < 0)
			text << part;
	};
	if (post->author->id != own)
		add(post->author->address);
	for (size_t i = 0; i < post->mentions.size() && i < 20; i++) {
		if (post->mentions[i].id != own)
			add(post->mentions[i].address);
	}
	if (!post->warning.IsEmpty()) {
		fWarning->SetText(post->warning);
		fShowWarning = true;
	}
	SetText(text);
	_UpdateVisibility();

	const std::map<BString, Kept>::iterator found
		= fKept.find(kept_name(fDraft));
	if (found == fKept.end())
		return;
	const Kept kept(found->second);
	fKept.erase(found);
	fDraft = kept.draft;
	fShowWarning = kept.showWarning;
	fWarning->SetText(kept.draft.warning);
	SetText(kept.draft.text);
	fStartText = kept.startText;
	for (size_t i = 0; i < fDraft.media.size(); i++)
		_LoadPicture(fDraft.media[i].path);
	fBusy = !fPublishing.IsEmpty() && fPublishing == kept_name(fDraft);
	fExpanded = true;
	show_view(fPlaceholder, false);
	show_view(fEditor, true);
	_ShowError(kept.error);
	_Update();
}


void
ComposeView::SetQuote(const PostRef& post)
{
	fDraft.quote = post->id;
	// a quote cannot be seen by more people than what it quotes
	if (post->visibility > fDraft.visibility) {
		fDraft.visibility = post->visibility;
		fKeepVisibility = true;
	}
	_UpdateVisibility();
	_Update();
}


void
ComposeView::SetEdit(const PostRef& post, const char* text,
	const char* warning)
{
	fDraft.edit = post->id;
	SetRedraft(post, text, warning);
	// what is at the server is not lost when nobody saves this
	fStartText = text;
	fPublish->SetLabel(word("saveEdit"));
}


void
ComposeView::SetRedraft(const PostRef& post, const char* text,
	const char* warning)
{
	fill_draft(&fDraft, *post);
	fKeepVisibility = true;
	for (size_t i = 0; i < fDraft.media.size(); i++)
		fDraft.media[i].name = word("mediaTab");
	if (warning != NULL && warning[0] != '\0') {
		fWarning->SetText(warning);
		fShowWarning = true;
	}
	SetText(text);
	// the post is gone: all of this is only here
	fStartText.Truncate(0);
	_UpdateVisibility();
}


bool
ComposeView::HasText() const
{
	return !fKept.empty() || _HasText();
}


void
ComposeView::_Keep()
{
	if (fReply == NULL || (!_HasText() && !fBusy))
		return;
	Kept kept;
	kept.draft = fDraft;
	if (!fBusy) {
		kept.draft.text.SetTo(fText->Text(), fText->TextLength());
		kept.draft.warning = fWarning->Text();
	}
	kept.reply = fReply;
	kept.startText = fStartText;
	kept.showWarning = fShowWarning;
	fKept[kept_name(fDraft)] = kept;
}


void
ComposeView::_ForEachDraft(const std::function<void(Draft& draft)>& change)
{
	change(fDraft);
	for (std::map<BString, Kept>::iterator i = fKept.begin();
			i != fKept.end(); ++i) {
		change(i->second.draft);
	}
}


bool
ComposeView::_HasText() const
{
	return is_worth_keeping(fDraft, BString(fText->Text(),
		fText->TextLength()), fStartText);
}


void
ComposeView::Clear()
{
	const Draft old(fDraft);
	fDraft = Draft();
	fDraft.account = old.account;
	fDraft.me = old.me;
	fKeepVisibility = false;
	_TakeDefaults();
	fReply = NULL;
	fThumbnails.clear();
	fShowWarning = false;
	fWarning->SetText("");
	_ShowError(NULL);
	SetText("");
	if (fBar) {
		fExpanded = false;
		show_view(fEditor, false);
		show_view(fPlaceholder, true);
	}
	_UpdateVisibility();
}


void
ComposeView::Expand()
{
	if (!fExpanded) {
		fExpanded = true;
		show_view(fPlaceholder, false);
		show_view(fEditor, true);
		_Update();
	}
	FocusText();
}


void
ComposeView::FocusText()
{
	fText->MakeFocus(true);
}


// #pragma mark - changes


void
ComposeView::_TextChanged()
{
	if (fColoring)
		return;
	fColoring = true;
	// people, hashtags and addresses in the colour of links
	const BString text(fText->Text(), fText->TextLength());
	const BFont font(be_plain_font);
	rgb_color color = ui_color(B_DOCUMENT_TEXT_COLOR);
	fText->SetFontAndColor(0, text.Length(), &font, B_FONT_ALL, &color);
	color = ui_color(B_LINK_TEXT_COLOR);
	const std::vector<WrittenPart> parts = find_parts(text);
	for (size_t i = 0; i < parts.size() && i < 500; i++) {
		fText->SetFontAndColor(parts[i].start, parts[i].end, &font,
			B_FONT_ALL, &color);
	}
	fColoring = false;
	_Update();
}


void
ComposeView::_Update()
{
	const Server limits = fAccount != NULL ? fAccount->limits : Server();
	const BString text(fText->Text(), fText->TextLength());
	int32 count = count_characters(text, limits.linkLength);
	if (fShowWarning)
		count += BString(fWarning->Text()).CountChars();
	BString shown;
	shown << count << '/' << limits.longestPost;
	fCounter->SetText(shown);
	fCounter->SetHighUIColor(count > limits.longestPost ? B_FAILURE_COLOR
		: B_PANEL_TEXT_COLOR);
	bool ready = fUploads == 0;
	for (size_t i = 0; i < fDraft.media.size(); i++)
		ready &= !fDraft.media[i].id.IsEmpty();
	BString trimmed(text);
	trimmed.Trim();
	fPublish->SetEnabled(fPublishing.IsEmpty() && ready && fAccount != NULL
		&& count <= limits.longestPost
		&& (!trimmed.IsEmpty() || !fDraft.media.empty()));
	fText->MakeEditable(!fBusy);
	fWarning->SetEnabled(!fBusy);
	fImageButton->SetEnabled(!fBusy
		&& (int32)fDraft.media.size() < limits.mostMedia);
	fWarningButton->SetEnabled(!fBusy);
	fWarningButton->SetValue(fShowWarning ? B_CONTROL_ON : B_CONTROL_OFF);
	show_view(fWarning, fShowWarning);
	show_view(fStrip, !fDraft.media.empty());
	_UpdateVisibility();
	if (Window() != NULL)
		fStrip->Changed();
}


void
ComposeView::_ShowError(const char* text)
{
	const bool show = text != NULL && text[0] != '\0';
	fErrorText = show ? text : "";
	if (show)
		fError->SetText(text);
	show_view(fError, show);
}


void
ComposeView::ToggleWarning()
{
	fShowWarning = !fShowWarning;
	_Update();
	if (fShowWarning)
		fWarning->MakeFocus(true);
	else
		FocusText();
}


void
ComposeView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCourier:
			Courier::Arrived(message);
			break;
		case B_OBSERVER_NOTICE_CHANGE:
			if (message->GetBool("modified", false))
				_TextChanged();
			break;
		case kMsgWarningText:
			_Update();
			break;
		case kMsgWarning:
			ToggleWarning();
			break;
		case kMsgImage:
			ChooseFiles();
			break;
		case kMsgFiles:
		case B_SIMPLE_DATA:
		{
			if (fBusy)
				break;
			entry_ref ref;
			for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
				AddFile(ref);
			if (message->HasRef("refs"))
				Expand();
			break;
		}
		case kMsgVisibility:
			fDraft.visibility = (post_visibility)message->GetInt32(
				"visibility", VISIBLE_PUBLIC);
			fKeepVisibility = true;
			_UpdateVisibility();
			break;
		case kMsgHide:
			fDraft.visibility = fDraft.visibility == VISIBLE_UNLISTED
				? VISIBLE_PUBLIC : VISIBLE_UNLISTED;
			fKeepVisibility = true;
			_UpdateVisibility();
			break;
		case kMsgPublish:
			Publish();
			break;
		case kMsgDescription:
		{
			const BString path(message->GetString("path", ""));
			const BString name(message->GetString("draft", ""));
			// the bar may be under another post by now
			_ForEachDraft([&](Draft& draft) {
				if ((fBar && kept_name(draft) != name)
					|| (!fPublishing.IsEmpty()
						&& kept_name(draft) == fPublishing)) {
					return;
				}
				for (size_t i = 0; i < draft.media.size(); i++) {
					if (draft.media[i].path == path) {
						draft.media[i].description
							= message->GetString("text", "");
					}
				}
			});
			fStrip->Changed();
			break;
		}
		case B_COLORS_UPDATED:
			BView::MessageReceived(message);
			_TextChanged();
			break;
		default:
			BView::MessageReceived(message);
			break;
	}
}


// #pragma mark - pictures


void
ComposeView::ChooseFiles()
{
	if (fBusy)
		return;
	if (fPanel == NULL) {
		BMessenger target(this);
		fPanel.reset(new BFilePanel(B_OPEN_PANEL, &target, NULL, B_FILE_NODE,
			true, new BMessage(kMsgFiles)));
	}
	fPanel->Show();
}


bool
ComposeView::AddFile(const entry_ref& _ref, const char* description)
{
	if (fAccount == NULL)
		return false;
	const Server& limits = fAccount->limits;
	BEntry entry(&_ref, true);
	BPath path;
	BNode node(&entry);
	off_t size = 0;
	char type[B_MIME_TYPE_LENGTH] = "";
	if (entry.GetPath(&path) != B_OK || !entry.IsFile()
		|| node.GetSize(&size) != B_OK) {
		return false;
	}
	if (BNodeInfo(&node).GetType(type) != B_OK || type[0] == '\0') {
		// a file from elsewhere that Tracker has not looked at yet
		BMimeType guessed;
		entry_ref ref;
		entry.GetRef(&ref);
		if (BMimeType::GuessMimeType(&ref, &guessed) == B_OK)
			strlcpy(type, guessed.Type(), sizeof(type));
	}
	const BString kind(type);
	const bool picture = kind.StartsWith("image/");
	if (!picture && !kind.StartsWith("video/") && !kind.StartsWith("audio/")) {
		_ShowError(B_TRANSLATE("Only pictures, video and sound can go with a "
			"post."));
		return false;
	}
	if (!limits.types.empty() && std::find(limits.types.begin(),
			limits.types.end(), kind) == limits.types.end()) {
		_ShowError(B_TRANSLATE("The server does not take this kind of "
			"file."));
		return false;
	}
	if ((int32)fDraft.media.size() >= limits.mostMedia) {
		_ShowError(B_TRANSLATE("There are as many files as the server "
			"takes."));
		return false;
	}
	if (size > (picture ? limits.largestPicture : limits.largestVideo)) {
		_ShowError(B_TRANSLATE("The file is too large for the server."));
		return false;
	}
	for (size_t i = 0; i < fDraft.media.size(); i++) {
		if (fDraft.media[i].path == path.Path())
			return false;
	}
	_ShowError(NULL);

	DraftMedia media;
	media.path = path.Path();
	media.name = path.Leaf();
	media.type = kind;
	media.description = description;
	fDraft.media.push_back(media);
	fUploads++;
	if (picture)
		_LoadPicture(media.path);
	const BString account(fAccount->id);
	fCourier.Do([this, account, media](int32* cancelled) -> Finish {
		DraftMedia sent(media);
		upload_media(account, &sent, cancelled);
		return [this, account, sent] {
			fUploads--;
			_ForEachDraft([&](Draft& draft) {
				for (size_t i = 0; i < draft.media.size(); i++) {
					DraftMedia& there = draft.media[i];
					// it may be taken off, or be for another account by now
					if (there.path == sent.path && there.id.IsEmpty()
						&& draft.account == account) {
						there.id = sent.id;
						there.error = sent.error;
					}
				}
			});
			_Update();
		};
	});
	_Update();
	return true;
}


void
ComposeView::_LoadPicture(const BString& path)
{
	fCourier.Do([this, path](int32* cancelled) -> Finish {
		std::shared_ptr<BBitmap> picture;
		BFile file(path, B_READ_ONLY);
		off_t size;
		if (file.GetSize(&size) == B_OK && size > 0
			&& size <= kLargestThumbnail) {
			BMallocIO data;
			if (data.SetSize(size) == B_OK
				&& file.Read(const_cast<void*>(data.Buffer()), size) == size) {
				picture.reset(decode_picture(data.Buffer(), size, 512, 512));
			}
		}
		return [this, path, picture] {
			fThumbnails[path] = picture;
			fStrip->Invalidate();
		};
	});
}


void
ComposeView::_RemoveMedia(int32 index)
{
	fThumbnails.erase(fDraft.media[index].path);
	fDraft.media.erase(fDraft.media.begin() + index);
	_Update();
	if (fDraft.media.empty())
		FocusText();
}


void
ComposeView::_EditDescription(int32 index)
{
	const DraftMedia& media = fDraft.media[index];
	(new AltTextWindow(Window(), BMessenger(this), kept_name(fDraft), media,
		fThumbnails[media.path], fAccount != NULL
			? fAccount->limits.longestDescription : 1500))->Show();
}


// #pragma mark - publishing


void
ComposeView::Publish()
{
	_Update();
	if (!fPublish->IsEnabled())
		return;
	fDraft.text.SetTo(fText->Text(), fText->TextLength());
	// what stands for a picture in a text that was pasted
	fDraft.text.ReplaceAll("\xef\xbf\xbc", "");
	fDraft.warning = fShowWarning ? fWarning->Text() : "";
	fBusy = true;
	_ShowError(NULL);
	_Update();
	const Draft draft(fDraft);
	fPublishing = kept_name(draft);
	fCourier.Do([this, draft](int32* cancelled) -> Finish {
		const Published result = publish(draft, cancelled);
		return [this, result] { _Published(result); };
	});
}


void
ComposeView::_Published(const Published& result)
{
	fPublishing.Truncate(0);
	const BString name(kept_name(result.draft));
	const bool here = name == kept_name(fDraft);
		// or somebody went to another post in the meantime
	const std::function<void(const PostRef&)> finished(fFinished);
	if (here) {
		fBusy = false;
		fDraft = result.draft;
	}
	if (result.answer.IsOk()) {
		if (here)
			Clear();
		else
			fKept.erase(name);
		_Update();
		if (finished)
			finished(result.post);
			// may close the window
		return;
	}
	BString text = error_text(result.answer);
	if (result.alreadyThere) {
		text = B_TRANSLATE("The server already has this post, as "
			"%visibility%. That cannot be changed. Delete it first, and then "
			"publish this one.");
		text.ReplaceAll("%visibility%",
			visibility_label(result.draft.sentVisibility));
	} else if (text.IsEmpty()) {
		text = result.answer.status == B_NOT_ALLOWED
			? B_TRANSLATE("The server did not accept this. Sign in again in "
				"Settings.")
			: word("networkError");
	}
	text << "\n" << B_TRANSLATE("Your text is still here.");
	if (!here) {
		const std::map<BString, Kept>::iterator found = fKept.find(name);
		if (found != fKept.end()) {
			found->second.draft = result.draft;
			found->second.error = text;
		}
		_Update();
		return;
	}
	_ShowError(text);
	_Update();
	FocusText();
}
