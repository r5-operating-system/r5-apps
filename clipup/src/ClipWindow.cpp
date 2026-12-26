/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The glass list with what was copied.
 */


#include "ClipWindow.h"

#include <Application.h>
#include <Bitmap.h>
#include <Catalog.h>
#include <Clipboard.h>
#include <DateTimeFormat.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <MessageFilter.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <StringFormat.h>
#include <TextView.h>
#include <TimeFormat.h>

#include <ChromeView.h>
#include <OverlayScrollView.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <SourceListView.h>
#include <TextField.h>
#include <Themes.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include <math.h>
#include <string.h>

#include <algorithm>

#include "AppParts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ClipWindow"


using namespace BAppearanceKit;


static const char* const kPinnedFile = "ClipUp/pinned";

// A program that copies a password marks it with this, as KDE's programs and
// KeePassXC do. ClipUp leaves it out.
static const char* const kSecretField = "x-kde-passwordManagerHint";
static const char* const kSecretValue = "secret";

enum {
	kMsgSearch = 'cwsr',
	kMsgPaste = 'cwps',
	kMsgPin = 'cwpn',
	kMsgForget = 'cwfg',
	kMsgForgetAll = 'cwfa',
	kMsgRowMenu = 'cwrm',
	kMsgMore = 'cwmr',
	kMsgMenuClosed = 'cwmc',
	kMsgShortcuts = 'cwsc'
};


static float
baseline(const BFont& font, float top, float bottom)
{
	font_height height;
	font.GetHeight(&height);
	return roundf((top + bottom + height.ascent - height.descent) / 2);
}


// A pin, in a field of 16 by 16.
static void
draw_pin(BView* view, BPoint corner, rgb_color color, bool filled)
{
	const float unit = px(16) / 16;
	const BPoint head[] = { BPoint(5, 2), BPoint(11, 2), BPoint(10, 7),
		BPoint(12, 10), BPoint(4, 10), BPoint(6, 7) };
	BPoint points[B_COUNT_OF(head)];
	for (size_t i = 0; i < B_COUNT_OF(head); i++)
		points[i] = corner + BPoint(head[i].x * unit, head[i].y * unit);
	view->PushState();
	view->SetHighColor(color);
	view->SetPenSize(std::max(1.0f, 1.3f * unit));
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	if (filled)
		view->FillPolygon(points, B_COUNT_OF(points));
	view->StrokePolygon(points, B_COUNT_OF(points));
	view->StrokeLine(corner + BPoint(8 * unit, 10 * unit),
		corner + BPoint(8 * unit, 14 * unit));
	view->PopState();
}


// #pragma mark - the list


class ClipItem : public BSourceListItem {
public:
	ClipItem(const Clip& clip, const BString& title, const BString& details,
		const BBitmap* icon)
		:
		BSourceListItem(title, ""),
		fId(clip.id),
		fPinned(clip.pinned),
		fDetails(details),
		fPicture(icon)
	{
	}

	uint64_t ClipId() const { return fId; }

	static float PinLeft(BRect frame)
	{
		return frame.right - px(8) - px(11) - px(16);
	}

	virtual void Update(BView* owner, const BFont* font)
	{
		BSourceListItem::Update(owner, font);
		SetHeight(px(52) + px(5));
			// a card, and the room below it
	}

	virtual void DrawItem(BView* owner, BRect frame, bool complete)
	{
		owner->PushState();
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color less = quiet(B_PANEL_BACKGROUND_COLOR, B_PANEL_TEXT_COLOR);
		BRect face = frame.InsetByCopy(px(8), 0);
		face.bottom -= px(5);
		if (IsSelected()) {
			// As in every other list of this kind (BSourceListView).
			owner->SetHighColor(ui_color(B_STATUS_BAR_COLOR));
			text = less = make_color(255, 255, 255);
		} else {
			// A light layer on the glass, or on the plain panel.
			const bool dark = ui_color(B_PANEL_BACKGROUND_COLOR).IsDark();
			owner->SetHighColor(255, 255, 255, dark ? 18 : 107);
		}
		const float radius = theme_corner_radius(B_THEME_CORNER_CARD);
		owner->FillRoundRect(face, radius, radius);

		const float left = face.left + px(11);
		float side = px(28);
		if (fPicture != NULL) {
			const BRect bounds = fPicture->Bounds();
			side = std::max(side, bounds.Width() + 1);
			owner->DrawBitmap(fPicture, BPoint(
				left + floorf((side - bounds.Width() - 1) / 2), face.top
					+ floorf((face.Height() - bounds.Height()) / 2)));
		}
		if (fPinned || IsSelected()) {
			draw_pin(owner, BPoint(PinLeft(frame), face.top
				+ floorf((face.Height() - px(16)) / 2)), less, fPinned);
		}
		const float textLeft = left + side + px(10);
		const float width = PinLeft(frame) - px(8) - textLeft;
		const float middle = roundf((face.top + face.bottom) / 2);
		BFont font(be_plain_font);
		_DrawText(owner, Label(), font, text, textLeft, width,
			middle - px(17), middle);
		font.SetSize(be_plain_font->Size() * 11 / 12);
		_DrawText(owner, fDetails, font, less, textLeft, width, middle,
			middle + px(15));
		owner->PopState();
	}

private:
	static void _DrawText(BView* owner, BString text, const BFont& font,
		rgb_color color, float left, float width, float top, float bottom)
	{
		font.TruncateString(&text, B_TRUNCATE_END, width);
		owner->SetFont(&font);
		owner->SetHighColor(color);
		owner->DrawString(text, BPoint(left, baseline(font, top, bottom)));
	}

	const uint64_t	fId;
	const bool		fPinned;
	const BString	fDetails;
	const BBitmap*	fPicture;
		// of the window, which makes the rows again when it changes one
};


class ClipListView : public BSourceListView {
public:
	ClipListView()
		:
		BSourceListView("clips")
	{
	}

	ClipItem* Selected() const
	{
		return dynamic_cast<ClipItem*>(ItemAt(CurrentSelection()));
	}

	void SelectNear(int32 index)
	{
		for (int32 i = std::max((int32)0, std::min(index, CountItems() - 1));
				i < CountItems(); i++) {
			if (_SelectClip(i))
				return;
		}
		for (int32 i = std::min(index, CountItems() - 1); i >= 0; i--) {
			if (_SelectClip(i))
				return;
		}
	}

	virtual void MouseDown(BPoint where)
	{
		const int32 index = IndexOf(where);
		ClipItem* const item = dynamic_cast<ClipItem*>(ItemAt(index));
		if (item == NULL)
			return;
		Select(index);
		int32 buttons = B_PRIMARY_MOUSE_BUTTON;
		if (Window()->CurrentMessage() != NULL)
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
		BMessage message(kMsgPaste);
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
			message.what = kMsgRowMenu;
			message.AddPoint("where", ConvertToScreen(where));
		} else if (where.x >= ClipItem::PinLeft(ItemFrame(index)) - px(6))
			message.what = kMsgPin;
		Window()->PostMessage(&message);
	}

	// The row under the mouse is the one that a key works on.
	virtual void MouseMoved(BPoint where, uint32 transit,
		const BMessage* dragged)
	{
		if (transit == B_INSIDE_VIEW && where != fLastPlace) {
			const int32 index = IndexOf(where);
			if (index != CurrentSelection())
				_SelectClip(index);
		}
		fLastPlace = where;
	}

private:
	bool _SelectClip(int32 index)
	{
		if (dynamic_cast<ClipItem*>(ItemAt(index)) == NULL)
			return false;
		Select(index);
		return true;
	}

	BPoint	fLastPlace;
};


// #pragma mark - the keys


// What the keys do, each key in a round label.
class KeysView : public BView {
public:
	KeysView()
		:
		BView("keys", B_WILL_DRAW)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		BFont font(be_plain_font);
		font.SetSize(be_plain_font->Size() * 11 / 12);
		SetFont(&font);
	}

	virtual BSize MinSize()
	{
		return BSize(_Go(false), px(20));
	}

	virtual BSize MaxSize()
	{
		return MinSize();
	}

	virtual BSize PreferredSize()
	{
		return MinSize();
	}

	virtual void Draw(BRect updateRect)
	{
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		_Go(true);
	}

private:
	// Draws the line, or only finds how wide it is.
	float _Go(bool draw)
	{
		const char* const words[][2] = {
			{ B_TRANSLATE_COMMENT("Enter", "The key"), B_TRANSLATE("paste") },
			{ "P", B_TRANSLATE("pin") },
			{ B_TRANSLATE_COMMENT("Del", "The key"), B_TRANSLATE("forget") }
		};
		BFont font;
		GetFont(&font);
		BFont bold(font);
		bold.SetFace(B_BOLD_FACE);
		const float base = baseline(font, 0, px(20));
		const rgb_color ink = ui_color(B_PANEL_TEXT_COLOR);
		float x = 0;
		for (const auto& word : words) {
			const float width = ceilf(bold.StringWidth(word[0])) + px(14);
			if (draw) {
				SetHighColor(ink.red, ink.green, ink.blue, 32);
				FillRoundRect(BRect(x, px(2), x + width - 1, px(18)), px(8),
					px(8));
				SetFont(&bold);
				SetHighColor(ink);
				DrawString(word[0], BPoint(x + px(7), base));
				SetFont(&font);
				DrawString(word[1], BPoint(x + width + px(5), base));
			}
			x += width + px(5) + ceilf(font.StringWidth(word[1])) + px(14);
		}
		return x;
	}
};


// #pragma mark - what is in a clip


static bool
is_text(const BMessage& data, const char** text, ssize_t* size)
{
	const void* bytes;
	if (data.FindData("text/plain", B_MIME_TYPE, &bytes, size) != B_OK)
		return false;
	*text = (const char*)bytes;
	return true;
}


static bool
is_secret(const BMessage& data)
{
	const void* hint;
	ssize_t size;
	return data.FindData(kSecretField, B_MIME_TYPE, &hint, &size) == B_OK
		&& size >= (ssize_t)strlen(kSecretValue)
		&& memcmp(hint, kSecretValue, strlen(kSecretValue)) == 0;
}


// The files that Tracker copied. Each has a field of its own.
static int32
find_files(const BMessage& data, entry_ref* first)
{
	int32 files = 0;
	char* name;
	type_code type;
	int32 count;
	for (int32 i = 0; data.GetInfo(B_REF_TYPE, i, &name, &type, &count)
			== B_OK; i++) {
		if (files == 0)
			data.FindRef(name, first);
		files += count;
	}
	return files;
}


static BBitmap*
find_picture(const BMessage& data)
{
	BMessage archive;
	if (data.FindMessage("image/bitmap", &archive) != B_OK
		&& data.FindMessage("image/x-vnd.Be-bitmap", &archive) != B_OK) {
		return NULL;
	}
	BBitmap* const picture
		= dynamic_cast<BBitmap*>(BBitmap::Instantiate(&archive));
	if (picture == NULL || picture->IsValid())
		return picture;
	delete picture;
	return NULL;
}


static BBitmap*
small_picture(const BBitmap* picture)
{
	const float width = picture->Bounds().Width() + 1;
	const float height = picture->Bounds().Height() + 1;
	const float scale = std::min(1.0f,
		std::min(px(52) / width, px(36) / height));
	const BRect frame(0, 0, std::max(1.0f, roundf(width * scale)) - 1,
		std::max(1.0f, roundf(height * scale)) - 1);
	BBitmap* const small = new BBitmap(frame, B_RGBA32, true);
	BView* const view = new BView(frame, NULL, B_FOLLOW_NONE, B_WILL_DRAW);
	small->AddChild(view);
	if (small->Lock()) {
		view->SetHighColor(0, 0, 0, 0);
		view->SetDrawingMode(B_OP_COPY);
		view->FillRect(frame);
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		view->DrawBitmapAsync(picture, picture->Bounds(), frame,
			B_FILTER_BITMAP_BILINEAR);
		view->Sync();
		small->Unlock();
	}
	return small;
}


static BBitmap*
make_icon(const BMessage& data, clip_kind kind)
{
	const float side = px(28);
	if (kind == kPictureClip) {
		const std::unique_ptr<BBitmap> picture(find_picture(data));
		if (picture != NULL)
			return small_picture(picture.get());
	}
	if (kind == kFilesClip) {
		entry_ref ref;
		BPath path;
		if (find_files(data, &ref) == 1 && path.SetTo(&ref) == B_OK) {
			if (BBitmap* const icon = r5_file_icon_bitmap(path.Path(), side))
				return icon;
		}
	}
	const char* type = "application/octet-stream";
	switch (kind) {
		case kTextClip:
			type = "text/plain";
			break;
		case kLinkClip:
			type = "application/x-vnd.Be-bookmark";
			break;
		case kPictureClip:
			type = "image";
			break;
		case kFilesClip:
			type = "application/x-vnd.Be-directory";
			break;
		case kOtherClip:
			break;
	}
	BBitmap* const icon = r5_mime_icon_bitmap(type, side);
	return icon != NULL
		? icon : r5_mime_icon_bitmap("application/octet-stream", side);
}


static void
describe(const BMessage& data, Clip* clip)
{
	entry_ref first;
	const int32 files = find_files(data, &first);
	const char* text;
	ssize_t size;
	if (files > 0) {
		clip->kind = kFilesClip;
		if (files == 1) {
			clip->title = first.name != NULL ? first.name : "";
			return;
		}
		static BStringFormat format(B_TRANSLATE("{0, plural,"
			"one{# file from %folder%}other{# files from %folder%}}"));
		BString title;
		format.Format(title, files);
		BPath path(&first);
		BPath folder;
		path.GetParent(&folder);
		title.ReplaceAll("%folder%", folder.InitCheck() == B_OK
			? folder.Leaf() : "?");
		clip->title = title.String();
	} else if (is_text(data, &text, &size)) {
		clip->kind = is_link(text, size) ? kLinkClip : kTextClip;
		clip->title = title_of_text(text, size);
		if (clip->title.empty())
			clip->title = B_TRANSLATE("Only spaces");
	} else if (BBitmap* const picture = find_picture(data)) {
		clip->kind = kPictureClip;
		BString title(B_TRANSLATE("Picture, %width% by %height%"));
		BString number;
		number << picture->Bounds().IntegerWidth() + 1;
		title.ReplaceFirst("%width%", number);
		number = "";
		number << picture->Bounds().IntegerHeight() + 1;
		title.ReplaceFirst("%height%", number);
		clip->title = title.String();
		delete picture;
	} else {
		clip->kind = kOtherClip;
		clip->title = B_TRANSLATE("Something that is not text or a picture");
	}
}


static BString
time_text(time_t time)
{
	const time_t now = ::time(NULL);
	const time_t minutes = (now - time) / 60;
	BString text;
	if (minutes < 1)
		return B_TRANSLATE("just now");
	if (minutes < 60) {
		static BStringFormat format(B_TRANSLATE("{0, plural,"
			"one{# minute ago}other{# minutes ago}}"));
		format.Format(text, minutes);
		return text;
	}
	struct tm then;
	struct tm today;
	localtime_r(&time, &then);
	localtime_r(&now, &today);
	if (then.tm_year == today.tm_year && then.tm_yday == today.tm_yday)
		BTimeFormat().Format(text, time, B_SHORT_TIME_FORMAT);
	else {
		BDateTimeFormat().Format(text, time, B_MEDIUM_DATE_FORMAT,
			B_SHORT_TIME_FORMAT);
	}
	return text;
}


static BString
details_text(const Clip& clip)
{
	BString text;
	switch (clip.kind) {
		case kTextClip:
			text = clip.app.empty() ? B_TRANSLATE("Text")
				: B_TRANSLATE("Text, from %app%");
			break;
		case kLinkClip:
			text = clip.app.empty() ? B_TRANSLATE("Link")
				: B_TRANSLATE("Link, from %app%");
			break;
		case kFilesClip:
			text = clip.app.empty() ? B_TRANSLATE("Files")
				: B_TRANSLATE("Files, from %app%");
			break;
		case kPictureClip:
		case kOtherClip:
			// The title says what it is.
			text = clip.app.empty() ? "" : B_TRANSLATE("From %app%");
			break;
	}
	text.ReplaceAll("%app%", clip.app.c_str());
	if (!text.IsEmpty())
		text << ", ";
	return text << time_text(clip.time);
}


// #pragma mark - ClipWindow


static filter_result
key_filter(BMessage* message, BHandler** target, BMessageFilter* filter)
{
	ClipWindow* const window = static_cast<ClipWindow*>(filter->Looper());
	return window->HandleKey(message, target)
		? B_SKIP_MESSAGE : B_DISPATCH_MESSAGE;
}


ClipWindow::ClipWindow()
	:
	BWindow(BRect(0, 0, 10, 10), kAppName, B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_ALL_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_NOT_MINIMIZABLE | B_NOT_MOVABLE | B_ASYNCHRONOUS_CONTROLS
			| B_AUTO_UPDATE_SIZE_LIMITS, B_ALL_WORKSPACES),
	fNextId(1),
	fMenuOpen(false)
{
	fRoot = new BChromeView("root", B_VERTICAL);
	fSearch = new BTextField("search");
	fSearch->SetPlaceholder(B_TRANSLATE("Search what you copied"));
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	fList = new ClipListView;
	BOverlayScrollView* const scroll = new BOverlayScrollView("scroll", fList,
		0, false, true, B_NO_BORDER);
	fMore = new BToolButton("more", R5_GLYPH_MORE, new BMessage(kMsgMore));
	fMore->SetToolTip(B_TRANSLATE("More"));
	BLayoutBuilder::Group<>(fRoot->GroupLayout())
		.AddGroup(B_VERTICAL, 0, 0)
			.SetInsets(px(12), px(12), px(12), px(6))
			.Add(fSearch)
			.End()
		.Add(scroll)
		.AddGroup(B_HORIZONTAL, 0, 0)
			.SetInsets(px(18), px(6), px(10), px(8))
			.Add(new KeysView)
			.AddGlue()
			.Add(fMore);
	fRoot->SetExplicitSize(BSize(px(430), px(530)));
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0).Add(fRoot);
	_UpdateIcons();
	AddCommonFilter(new BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE,
		B_KEY_DOWN, key_filter));

	_LoadPinned();
	be_clipboard->StartWatching(this);
	_Copied();
		// what was copied before ClipUp started
	// Starts the looper, without a window on the screen.
	Hide();
	Show();
}


ClipWindow::~ClipWindow()
{
	be_clipboard->StopWatching(this);
	fList->MakeEmpty();
}


void
ClipWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	BWindow::DispatchMessage(message, handler);
	if (message->what == B_COLORS_UPDATED && handler == this)
		_UpdateIcons();
}


void
ClipWindow::MessageReceived(BMessage* message)
{
	ClipItem* const item = fList->Selected();
	switch (message->what) {
		case B_CLIPBOARD_CHANGED:
			_Copied();
			break;
		case kMsgShow:
			_Open();
			break;
		case kMsgToggle:
			if (IsHidden())
				_Open();
			else
				_Close();
			break;
		case kMsgSearch:
			_Fill();
			fList->SelectNear(0);
			fList->ScrollTo(B_ORIGIN);
			break;
		case kMsgPaste:
			if (item != NULL)
				_Paste(item->ClipId());
			break;
		case kMsgPin:
			if (item != NULL)
				_Pin(item->ClipId());
			break;
		case kMsgForget:
			if (item != NULL)
				_Forget(item->ClipId());
			break;
		case kMsgForgetAll:
			_ForgetAll();
			break;
		case kMsgRowMenu:
			_ShowRowMenu(message);
			break;
		case kMsgMore:
			_ShowMenu();
			break;
		case kMsgMenuClosed:
			fMenuOpen = false;
			break;
		case kMsgShortcuts:
			_Close();
			r5_settings_open_page("shortcuts");
			break;
		case B_ABOUT_REQUESTED:
			_Close();
			be_app->PostMessage(B_ABOUT_REQUESTED);
			break;
		case B_WINDOW_EFFECTS_CHANGED:
			fRoot->MessageReceived(message);
			fList->MessageReceived(message);
			BWindow::MessageReceived(message);
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
ClipWindow::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	// A click beside the list is for what is there.
	if (!active && !fMenuOpen && !IsHidden())
		_Close();
}


bool
ClipWindow::QuitRequested()
{
	_Close();
	return false;
}


bool
ClipWindow::HandleKey(const BMessage* message, BHandler** target)
{
	const char* bytes;
	if (message->FindString("bytes", &bytes) != B_OK)
		return false;
	const uint32 modifiers = message->GetInt32("modifiers", 0);
	if ((modifiers & (B_COMMAND_KEY | B_CONTROL_KEY | B_OPTION_KEY)) != 0)
		return false;
	const bool typing = fSearch->TextView()->IsFocus();
	const bool empty = fSearch->Text()[0] == '\0';
	switch (bytes[0]) {
		case B_ESCAPE:
			if (empty)
				_Close();
			else
				fSearch->SetText("");
			return true;
		case B_UP_ARROW:
		case B_DOWN_ARROW:
			fList->KeyDown(bytes, 1);
			return true;
		case B_ENTER:
			PostMessage(kMsgPaste);
			return true;
		case B_DELETE:
			if (typing && !empty)
				return false;
			PostMessage(kMsgForget);
			return true;
	}
	if (typing || (uint8)bytes[0] <= ' ')
		return false;
	if (strcasecmp(bytes, "p") == 0) {
		PostMessage(kMsgPin);
		return true;
	}
	// Any other letter starts a search.
	fSearch->MakeFocus(true);
	*target = fSearch->TextView();
	return false;
}


void
ClipWindow::_Open()
{
	if (!IsHidden()) {
		Activate();
		return;
	}
	fTarget.Find();
	fSearch->SetText("");
	_Fill();
	fList->DeselectAll();
	fList->SelectNear(0);
	fList->ScrollTo(B_ORIGIN);
	fList->MakeFocus(true);
	CenterOnScreen();
	Show();
	BView* const parts[] = { fRoot };
	show_glass(this, parts, 1);
	set_window_corner_radius(this, theme_corner_radius(B_THEME_CORNER_PANEL));
	set_window_shadow(this, B_WINDOW_SHADOW_FULL);
	set_window_edge_line(this, mix_color(ui_color(B_PANEL_BACKGROUND_COLOR),
		ui_color(B_PANEL_TEXT_COLOR), 60), 1);
	Activate();
}


void
ClipWindow::_Close()
{
	if (!IsHidden())
		Hide();
}


// #pragma mark - the clips


void
ClipWindow::_Copied()
{
	if (!be_clipboard->Lock())
		return;
	const BMessage data(*be_clipboard->Data());
	const team_id team = be_clipboard->DataSource().Team();
	be_clipboard->Unlock();
	if (data.IsEmpty() || is_secret(data))
		return;
	app_info info;
	const bool known = be_roster->GetRunningAppInfo(team, &info) == B_OK;
	_AddContents(data, time(NULL), known ? info.ref.name : "",
		team == be_app->Team(), false);
	if (!IsHidden()) {
		_Fill();
		fList->SelectNear(0);
	}
}


void
ClipWindow::_AddContents(const BMessage& data, time_t time, const char* app,
	bool own, bool pinned)
{
	BMallocIO flat;
	if (data.Flatten(&flat) != B_OK)
		return;
	Clip clip;
	clip.id = fNextId++;
	clip.hash = contents_hash(flat.Buffer(), flat.BufferLength());
	clip.size = flat.BufferLength();
	clip.time = time;
	clip.pinned = pinned;
	clip.app = app;
	describe(data, &clip);
	std::vector<uint64_t> gone;
	const uint64_t id = fClips.Add(clip, own, &gone);
	Contents& contents = fContents[id];
	contents.data = data;
	contents.icon.reset(make_icon(data, clip.kind));
	_Dropped(gone);
}


void
ClipWindow::_Dropped(const std::vector<uint64_t>& gone)
{
	for (const uint64_t id : gone)
		fContents.erase(id);
}


void
ClipWindow::_Fill()
{
	struct tm day;
	const time_t now = time(NULL);
	localtime_r(&now, &day);
	day.tm_hour = day.tm_min = day.tm_sec = 0;
	day.tm_isdst = -1;
	const std::string search(fSearch->Text());
	const std::vector<ClipRow> rows = fClips.Rows(search, mktime(&day));

	for (int32 i = fList->CountItems(); i-- > 0;)
		delete fList->RemoveItem(i);
	for (const ClipRow& row : rows) {
		const char* heading = NULL;
		switch (row.heading) {
			case kPinnedHeading:
				heading = B_TRANSLATE("Pinned");
				break;
			case kTodayHeading:
				heading = B_TRANSLATE("Today");
				break;
			case kEarlierHeading:
				heading = B_TRANSLATE("Earlier");
				break;
			case kNoHeading:
				break;
		}
		if (heading != NULL) {
			fList->AddItem(new BSourceListItem(heading, "", NULL,
				B_SOURCE_LIST_HEADING));
			continue;
		}
		const Clip& clip = fClips.All()[row.index];
		fList->AddItem(new ClipItem(clip, clip.title.c_str(),
			details_text(clip), fContents[clip.id].icon.get()));
	}
	if (rows.empty()) {
		fList->AddItem(new BSourceListItem(search.empty()
				? B_TRANSLATE("Nothing copied yet")
				: B_TRANSLATE("Nothing found"), "", NULL,
			B_SOURCE_LIST_HEADING));
	}
}


void
ClipWindow::_Paste(uint64_t id)
{
	const auto found = fContents.find(id);
	if (found == fContents.end())
		return;
	status_t status = B_ERROR;
	if (be_clipboard->Lock()) {
		be_clipboard->Clear();
		*be_clipboard->Data() = found->second.data;
		status = be_clipboard->Commit();
		be_clipboard->Unlock();
	}
	_Close();
	if (status == B_OK)
		fTarget.Paste();
	else
		warn(B_TRANSLATE("This cannot be put on the clipboard."), status);
}


void
ClipWindow::_Pin(uint64_t id)
{
	const Clip* const clip = fClips.Find(id);
	if (clip == NULL)
		return;
	std::vector<uint64_t> gone;
	fClips.SetPinned(id, !clip->pinned, &gone);
	_Dropped(gone);
	_SavePinned();
	_Fill();
	for (int32 i = 0; i < fList->CountItems(); i++) {
		ClipItem* const item = dynamic_cast<ClipItem*>(fList->ItemAt(i));
		if (item != NULL && item->ClipId() == id)
			fList->Select(i);
	}
	fList->ScrollToSelection();
}


void
ClipWindow::_Forget(uint64_t id)
{
	const Clip* const clip = fClips.Find(id);
	const bool pinned = clip != NULL && clip->pinned;
	const int32 place = fList->CurrentSelection();
	fClips.Remove(id);
	fContents.erase(id);
	if (pinned)
		_SavePinned();
	_Fill();
	fList->SelectNear(place);
}


void
ClipWindow::_ForgetAll()
{
	std::vector<uint64_t> gone;
	fClips.RemoveUnpinned(&gone);
	_Dropped(gone);
	_Fill();
	fList->SelectNear(0);
}


void
ClipWindow::_LoadPinned()
{
	const BString path = settings_file(kPinnedFile);
	BMessage saved;
	const status_t status = read_message(path, &saved);
	if (status == B_ENTRY_NOT_FOUND)
		return;
	if (status != B_OK) {
		keep_damaged_file(path);
		return;
	}
	// The oldest first, so that the latest ends in front.
	BMessage clip;
	for (int32 i = 0; saved.FindMessage("clip", i, &clip) == B_OK; i++) {
		BMessage data;
		if (clip.FindMessage("data", &data) == B_OK) {
			_AddContents(data, clip.GetInt64("time", 0),
				clip.GetString("app", ""), false, true);
		}
	}
}


void
ClipWindow::_SavePinned()
{
	BMessage saved;
	const std::vector<Clip>& all = fClips.All();
	for (size_t i = all.size(); i-- > 0;) {
		if (!all[i].pinned)
			continue;
		BMessage clip;
		clip.AddMessage("data", &fContents[all[i].id].data);
		clip.AddInt64("time", all[i].time);
		clip.AddString("app", all[i].app.c_str());
		saved.AddMessage("clip", &clip);
	}
	const status_t status = write_message(settings_file(kPinnedFile), saved);
	if (status != B_OK)
		warn(B_TRANSLATE("What you pinned cannot be saved."), status);
}


// #pragma mark - menus


// Says when it is gone, because the window stays open while it is there.
class ClipMenu : public BPopUpMenu {
public:
	ClipMenu(BWindow* window)
		:
		BPopUpMenu("menu", false, false),
		fWindow(window)
	{
		SetAsyncAutoDestruct(true);
	}

	virtual void DetachedFromWindow()
	{
		BPopUpMenu::DetachedFromWindow();
		fWindow.SendMessage(kMsgMenuClosed);
	}

private:
	BMessenger	fWindow;
};


void
ClipWindow::_ShowRowMenu(BMessage* message)
{
	ClipItem* const item = fList->Selected();
	const Clip* const clip
		= item != NULL ? fClips.Find(item->ClipId()) : NULL;
	if (clip == NULL)
		return;
	ClipMenu* const menu = new ClipMenu(this);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Paste"),
		new BMessage(kMsgPaste)));
	menu->AddItem(new BMenuItem(clip->pinned
		? B_TRANSLATE("Unpin") : B_TRANSLATE("Pin"), new BMessage(kMsgPin)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Forget"),
		new BMessage(kMsgForget)));
	menu->SetTargetForItems(this);
	fMenuOpen = true;
	menu->Go(message->GetPoint("where", BPoint()), true, true, true);
}


void
ClipWindow::_ShowMenu()
{
	ClipMenu* const menu = new ClipMenu(this);
	menu->AddItem(new BMenuItem(
		B_TRANSLATE("Forget everything that is not pinned"),
		new BMessage(kMsgForgetAll)));
	menu->AddItem(new BMenuItem(
		B_TRANSLATE("Keyboard shortcuts" B_UTF8_ELLIPSIS),
		new BMessage(kMsgShortcuts)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("About ClipUp" B_UTF8_ELLIPSIS),
		new BMessage(B_ABOUT_REQUESTED)));
	BMenuItem* const stop = new BMenuItem(B_TRANSLATE("Stop ClipUp"),
		new BMessage(kMsgStop));
	menu->AddItem(stop);
	menu->SetTargetForItems(this);
	stop->SetTarget(be_app);
	fMenuOpen = true;
	menu->Go(fMore->ConvertToScreen(fMore->Bounds().LeftBottom()), true, true,
		true);
}


void
ClipWindow::_UpdateIcons()
{
	BBitmap* const symbol = r5_glyph_bitmap(R5_GLYPH_SEARCH, px(16),
		quiet(B_DOCUMENT_BACKGROUND_COLOR, B_DOCUMENT_TEXT_COLOR));
	fSearch->SetIcon(symbol);
	delete symbol;
}
