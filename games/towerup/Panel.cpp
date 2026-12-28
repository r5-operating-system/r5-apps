/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A sheet of glass that floats over the tower.
 */


#include "Panel.h"

#include <Application.h>
#include <Control.h>
#include <GroupLayout.h>
#include <LayoutUtils.h>
#include <ScrollBar.h>
#include <TextView.h>

#include <algorithm>
#include <atomic>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <ChromeView.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <Themes.h>
#include <WindowEffects.h>

#include "FrameCorners.h"


using namespace BAppearanceKit;


// Also read by the threads of the panels
static std::atomic<bool> sHighContrast(false);


void
set_high_contrast(bool on)
{
	sHighContrast = on;
}


bool
has_high_contrast()
{
	return sHighContrast;
}


rgb_color
panel_text_color()
{
	return sHighContrast ? make_color(255, 255, 255)
		: ui_color(B_PANEL_TEXT_COLOR);
}


rgb_color
panel_accent_color()
{
	return sHighContrast ? make_color(255, 216, 0)
		: ui_color(B_CONTROL_HIGHLIGHT_COLOR);
}


rgb_color
card_face_color()
{
	if (sHighContrast)
		return make_color(0, 0, 0);
	const bool light = ui_color(B_PANEL_BACKGROUND_COLOR).IsLight();
	return make_color(255, 255, 255, light ? 130 : 16);
}


rgb_color
card_line_color()
{
	if (sHighContrast)
		return make_color(255, 255, 255);
	const bool light = ui_color(B_PANEL_BACKGROUND_COLOR).IsLight();
	return light ? make_color(0, 0, 0, 34) : make_color(255, 255, 255, 46);
}


rgb_color
good_color()
{
	return sHighContrast ? make_color(120, 255, 140)
		: ui_color(B_PANEL_BACKGROUND_COLOR).IsLight()
			? make_color(0, 122, 30) : make_color(104, 208, 126);
}


rgb_color
bad_color()
{
	return sHighContrast ? make_color(255, 150, 140)
		: ui_color(B_PANEL_BACKGROUND_COLOR).IsLight()
			? make_color(190, 40, 28) : make_color(255, 134, 118);
}


rgb_color
star_color()
{
	return sHighContrast ? panel_accent_color()
		: ui_color(B_PANEL_BACKGROUND_COLOR).IsLight()
			? make_color(166, 108, 0) : make_color(240, 180, 40);
}


static void
set_ground(BView* view)
{
	const rgb_color black = make_color(0, 0, 0);
	if (sHighContrast) {
		if (view->ViewUIColor() == B_PANEL_BACKGROUND_COLOR)
			view->SetViewColor(black);
	} else if (view->ViewUIColor() == B_NO_COLOR
		&& view->ViewColor() == black) {
		view->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}
	for (BView* child = view->ChildAt(0); child != NULL;
			child = child->NextSibling()) {
		set_ground(child);
	}
}


void
dress_views(BView* root)
{
	set_chrome_glass(root, !sHighContrast);
	set_ground(root);
}


void
draw_card(BView* view, BRect frame)
{
	const float radius = theme_corner_radius(B_THEME_CORNER_PANEL) > 0
		? roundf(8 * be_plain_font->Size() / 12) : 0;
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	view->SetHighColor(card_face_color());
	r5_fill_round_rect(view, frame, radius, radius);
	view->SetHighColor(card_line_color());
	if (radius > 0)
		view->StrokeRoundRect(frame, radius, radius);
	else
		view->StrokeRect(frame);
	view->PopState();
}


static rgb_color
edge_color()
{
	if (sHighContrast)
		return make_color(255, 255, 255);
	const rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color color = make_color(255, 255, 255);
	color.alpha = panel.IsLight() ? 170 : 50;
	return color;
}


rgb_color
quiet_text_color()
{
	if (sHighContrast)
		return make_color(255, 255, 255);
	const rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	return mix_color(panel, ui_color(B_PANEL_TEXT_COLOR),
		panel.IsLight() ? 215 : 175);
}


GlassLabel::GlassLabel(const char* text, bool quiet)
	:
	BStringView("label", text),
	fInk(quiet ? kQuietInk : kPlainInk)
{
}


void
GlassLabel::AttachedToWindow()
{
	BStringView::AttachedToWindow();
	SetDrawingMode(B_OP_OVER);
	_SetColor();
}


void
GlassLabel::MessageReceived(BMessage* message)
{
	BStringView::MessageReceived(message);
	if (message->what == B_COLORS_UPDATED)
		_SetColor();
}


void
GlassLabel::_SetColor()
{
	switch (fInk) {
		case kPlainInk:
			if (sHighContrast)
				SetHighColor(panel_text_color());
			else
				SetHighUIColor(B_PANEL_TEXT_COLOR);
			break;
		case kQuietInk:
			SetHighColor(quiet_text_color());
			break;
		case kGoodInk:
			SetHighColor(good_color());
			break;
		case kBadInk:
			SetHighColor(bad_color());
			break;
		case kStarInk:
			SetHighColor(star_color());
			break;
	}
	Invalidate();
}


void
GlassLabel::SetInk(Ink ink)
{
	if (ink == fInk)
		return;
	fInk = ink;
	_SetColor();
}


// #pragma mark - PanelChoice


PanelChoice::PanelChoice(const char* name, BMessage* message)
	:
	BSegmentedControl(name, message),
	fLeast(0)
{
}


void
PanelChoice::SetLeast(float width)
{
	fLeast = width;
	InvalidateLayout();
}


BSize
PanelChoice::MinSize()
{
	return PreferredSize();
}


BSize
PanelChoice::PreferredSize()
{
	BSize size = BSegmentedControl::PreferredSize();
	size.width = std::max(size.width, fLeast);
	return size;
}


BSize
PanelChoice::MaxSize()
{
	return PreferredSize();
}


// #pragma mark - PanelToolButton


PanelToolButton::PanelToolButton(const char* name, int32 glyph,
	BMessage* message)
	:
	BToolButton(name, glyph, message)
{
}


PanelToolButton::PanelToolButton(const char* name, const char* label,
	BMessage* message)
	:
	BToolButton(name, label, message)
{
}


// BToolButton draws with the colors of the theme.
void
PanelToolButton::Draw(BRect updateRect)
{
	if (!sHighContrast) {
		BToolButton::Draw(updateRect);
		return;
	}
	const BRect bounds = Bounds();
	const bool on = IsEnabled() && Value() == B_CONTROL_ON;
	if (on) {
		SetHighColor(panel_accent_color());
		FillRect(bounds);
	}
	const rgb_color ink = on ? make_color(0, 0, 0)
		: IsEnabled() ? panel_text_color() : make_color(128, 128, 128);
	if (Label() != NULL && Label()[0] != '\0') {
		font_height height;
		GetFontHeight(&height);
		SetHighColor(ink);
		SetDrawingMode(B_OP_OVER);
		DrawString(Label(), BPoint(roundf((bounds.Width()
			- StringWidth(Label())) / 2), roundf((bounds.Height()
				+ height.ascent - height.descent) / 2)));
		SetDrawingMode(B_OP_COPY);
		return;
	}
	const float side = roundf(16 * be_plain_font->Size() / 12);
	BRect frame(0, 0, side, side);
	frame.OffsetTo(floorf((bounds.Width() - side) / 2),
		floorf((bounds.Height() - side) / 2));
	r5_glyph_draw(this, (r5_glyph)Glyph(), frame, ink);
}


void
draw_ring(BView* view, BRect frame, float radius)
{
	draw_ring(view, frame, radius, sHighContrast ? panel_accent_color()
		: ui_color(B_KEYBOARD_NAVIGATION_COLOR));
}


void
draw_ring(BView* view, BRect frame, float radius, rgb_color color)
{
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	view->SetHighColor(color);
	view->SetPenSize(2);
	frame.InsetBy(1, 1);
	if (radius > 0)
		view->StrokeRoundRect(frame, radius, radius);
	else
		view->StrokeRect(frame);
	view->PopState();
}


void
find_navigable(BView* view, std::vector<BView*>& found)
{
	if (view->IsHidden(view))
		return;
	const BControl* const control = dynamic_cast<BControl*>(view);
	if ((view->Flags() & B_NAVIGABLE) != 0
		&& (control == NULL || control->IsEnabled())) {
		found.push_back(view);
	}
	for (BView* child = view->ChildAt(0); child != NULL;
			child = child->NextSibling()) {
		find_navigable(child, found);
	}
}


void
scroll_into_view(BView* view)
{
	BView* target = view;
	while (target != NULL && target->ScrollBar(B_VERTICAL) == NULL)
		target = target->Parent();
	if (target == NULL || target == view)
		return;
	const BRect frame = target->ConvertFromScreen(
		view->ConvertToScreen(view->Bounds()));
	const BRect seen = target->Bounds();
	BScrollBar* const bar = target->ScrollBar(B_VERTICAL);
	if (frame.top < seen.top)
		bar->SetValue(frame.top);
	else if (frame.bottom > seen.bottom)
		bar->SetValue(std::min(frame.top, bar->Value() + frame.bottom
			- seen.bottom));
}


// #pragma mark - MarkGroup


MarkGroup::MarkGroup(orientation direction, float spacing)
	:
	BGroupView(direction, spacing),
	fMarked(NULL)
{
	SetFlags(Flags() | B_WILL_DRAW | B_DRAW_ON_CHILDREN);
}


void
MarkGroup::SetMarked(BView* child)
{
	if (child == fMarked)
		return;
	for (BView* const view : { fMarked, child }) {
		if (view != NULL)
			Invalidate(view->Frame());
	}
	fMarked = child;
}


void
MarkGroup::DrawAfterChildren(BRect updateRect)
{
	if (fMarked != NULL) {
		draw_ring(this, fMarked->Frame(),
			theme_corner_radius(B_THEME_CORNER_CONTROL));
	}
}


// #pragma mark - PanelView


class PanelView : public BChromeView {
public:
	PanelView(orientation direction, float spacing, bool hasTab)
		:
		BChromeView("panel", direction, spacing),
		fHasTab(hasTab)
	{
	}

	virtual void Draw(BRect updateRect)
	{
		// The theme draws the border of a window with a tab.
		if (fHasTab && !has_high_contrast())
			return;
		// The compositor carries the line round the corners.
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		SetHighColor(edge_color());
		StrokeRect(Bounds());
		if (has_high_contrast())
			StrokeRect(Bounds().InsetByCopy(1, 1));
		SetDrawingMode(B_OP_COPY);
	}

private:
	const bool	fHasTab;
};


// #pragma mark - Panel


static void
invalidate_all(BView* view)
{
	GlassLabel* const label = dynamic_cast<GlassLabel*>(view);
	if (label != NULL)
		label->Refresh();
	view->Invalidate();
	for (BView* child = view->ChildAt(0); child != NULL;
			child = child->NextSibling()) {
		invalidate_all(child);
	}
}


Panel::Panel(BWindow* over, const char* name, orientation direction,
	float spacing, bool round, bool keys, uint32 close)
	:
	BWindow(BRect(0, 0, 100, 40), name, close != 0
			? B_TITLED_WINDOW_LOOK : B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_SUBSET_WINDOW_FEEL,
		(close != 0 ? 0 : B_NOT_MOVABLE | B_NOT_CLOSABLE)
			| B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE
			| B_ASYNCHRONOUS_CONTROLS | (keys ? 0 : B_AVOID_FOCUS)),
	fOver(over),
	fRound(round),
	fKeys(keys),
	fGlass(false),
	fPress(0),
	fClose(close),
	fMoved(false),
	fName(name),
	fMayEnd(false),
	fRadius(-1)
{
	AddToSubset(over);
	set_window_glass(this, true);
	set_window_shadow(this, B_WINDOW_SHADOW_FULL);
	set_window_transition(this, B_SLIDE_NONE, 0, 120000, 90000);
	SetLayout(new BGroupLayout(B_VERTICAL, 0));
	fView = new PanelView(direction, spacing, close != 0);
	GetLayout()->AddView(fView);
}


BGroupLayout*
Panel::Content()
{
	return fView->GroupLayout();
}


void
Panel::SetSizes(float spacing, float x, float y)
{
	const float unit = be_plain_font->Size() / 12;
	Content()->SetSpacing(roundf(spacing * unit));
	Content()->SetInsets(roundf(x * unit), roundf(y * unit),
		roundf(x * unit), roundf(y * unit));
}


void
Panel::TakeKeyboard()
{
	std::vector<BView*> found;
	find_navigable(fView, found);
	if (found.empty())
		return;
	Activate();
	found.front()->MakeFocus();
	scroll_into_view(CurrentFocus());
}


// app_server says where it is now, also after Place().
void
Panel::FrameMoved(BPoint where)
{
	BWindow::FrameMoved(where);
	if (fClose == 0 || fPlaces.empty()
		|| std::find(fPlaces.begin(), fPlaces.end(), where)
			!= fPlaces.end()) {
		return;
	}
	BMessage moved(kMsgPanelMoved);
	moved.AddPointer("panel", this);
	moved.AddPoint("where", where);
	fOver.SendMessage(&moved);
}


bool
Panel::IsMoved(BPoint& offset) const
{
	offset = fOffset;
	return fMoved;
}


void
Panel::SetOffset(BPoint offset)
{
	fMoved = true;
	fOffset = offset;
}


void
Panel::ForgetPlace()
{
	fMoved = false;
}


float
Panel::TabHeight()
{
	return fClose == 0 && !fIsTab ? 0 : std::max(0.0f, Frame().top
		- DecoratorFrame().top);
}


void
Panel::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	if (fKeys && !active && CurrentFocus() != NULL && !_Writes())
		CurrentFocus()->MakeFocus(false);
}


void
Panel::SetPressMessage(uint32 what, BView* where)
{
	fPress = what;
	fPressPlace = where;
}


void
Panel::SetNoShadow()
{
	// Without a border there is none by default.
	set_window_shadow(this, B_WINDOW_SHADOW_DEFAULT);
}


bool
Panel::BecomeTab(const char* title, uint32 what)
{
	const window_look look = Look();
	const uint32 flags = Flags();
	// With the close box, as the tab of a window has
	SetLook(B_TITLED_WINDOW_LOOK);
	SetFlags(flags & ~B_NOT_CLOSABLE);
	fIsTab = set_tab_button(this, what);
	if (fIsTab)
		SetTitle(title);
	else {
		SetLook(look);
		SetFlags(flags);
	}
	return fIsTab;
}


float
Panel::Border() const
{
	return Frame().left - DecoratorFrame().left;
}


void
Panel::SetStaysBehind()
{
	// app_server activates a window at a click in it, unless it has this
	// flag. The click still arrives.
	SetFlags(Flags() | B_WILL_ACCEPT_FIRST_CLICK);
}


void
Panel::Show()
{
	BWindow::Show();
	if (!fGlass && Lock()) {
		fGlass = true;
		dress_views(fView);
		Unlock();
	}
}


void
Panel::Dress()
{
	set_window_glass(this, !sHighContrast);
	BMessage colors(B_COLORS_UPDATED);
	PostMessage(&colors, fView);
	dress_views(fView);
	fRadius = -1;
	Place(Frame().LeftTop(), Frame().Size());
	invalidate_all(fView);
}


BSize
wanted_size(BView* view)
{
	BSize wanted = view->PreferredSize();
	BGroupLayout* const group = dynamic_cast<BGroupLayout*>(
		view->GetLayout());
	if (group != NULL) {
		// Counted as BGroupLayout does, in whole pixels
		const bool across = group->Orientation() == B_HORIZONTAL;
		float along = 0;
		float beside = 0;
		int count = 0;
		for (int32 i = 0; i < group->CountItems(); i++) {
			BLayoutItem* const item = group->ItemAt(i);
			if (!item->IsVisible())
				continue;
			const BSize size = item->View() != NULL
				? wanted_size(item->View()) : item->PreferredSize();
			along += floorf(across ? size.width : size.height) + 1;
			beside = std::max(beside, across ? size.height : size.width);
			count++;
		}
		along += std::max(0, count - 1) * floorf(group->Spacing()) - 1;
		float left;
		float top;
		float right;
		float bottom;
		group->GetInsets(&left, &top, &right, &bottom);
		wanted.width = std::max(wanted.width,
			(across ? along : beside) + left + right);
		wanted.height = std::max(wanted.height,
			(across ? beside : along) + top + bottom);
		wanted = BLayoutUtils::ComposeSize(view->ExplicitPreferredSize(),
			wanted);
	}
	const BSize least = view->MinSize();
	const BSize most = view->MaxSize();
	return BSize(std::max(least.width, std::min(wanted.width, most.width)),
		std::max(least.height, std::min(wanted.height, most.height)));
}


static void
renew_layouts(BView* view)
{
	for (int32 i = 0; BView* const child = view->ChildAt(i); i++)
		renew_layouts(child);
	if (view->GetLayout() != NULL)
		view->GetLayout()->InvalidateLayout();
	view->InvalidateLayout();
}


void
Panel::Renew()
{
	renew_layouts(fView);
}


BSize
Panel::WantedSize(BSize most)
{
	if (fIsTab) {
		// The theme makes the tab as wide as its title and the box need, at
		// most as wide as this. The height does not show.
		const float unit = be_plain_font->Size() / 12;
		return BSize(ceilf(be_bold_font->StringWidth(Title()))
			+ roundf(80 * unit), 20);
	}
	const BSize wanted = wanted_size(fView);
	return BSize(ceilf(std::min(wanted.width, most.width)),
		ceilf(std::min(wanted.height, most.height)));
}


void
Panel::Report(BSize most, const char* more)
{
	static const bool wanted = getenv("TOWERUP_PANELS") != NULL;
	if (!wanted)
		return;
	const BSize size = wanted_size(fView);
	const BRect frame = Frame();
	BString text;
	text.SetToFormat("panel %s: wanted %g x %g, given %g x %g%s%s", fName.String(),
		ceilf(size.width), ceilf(size.height), frame.Width(), frame.Height(),
		frame.Width() < std::min(ceilf(size.width), most.width)
			|| frame.Height() < std::min(ceilf(size.height), most.height)
			? ", CUT" : "", more);
	if (text == fReported)
		return;
	fReported = text;
	printf("%s\n", text.String());
	fflush(stdout);
}


void
Panel::Place(BPoint where, BSize size)
{
	const BRect frame = Frame();
	if (fClose != 0) {
		fPlaces.push_back(where);
		if (fPlaces.size() > 12)
			fPlaces.pop_front();
	}
	if (frame.LeftTop() != where)
		MoveTo(where);
	if (frame.Width() != size.width || frame.Height() != size.height)
		ResizeTo(size.width, size.height);
	// Its border and corners come with the tab.
	if (fClose != 0 || fIsTab)
		return;
	// Square under R5, round under R5 Modern
	float radius = fFlat ? 0 : theme_corner_radius(B_THEME_CORNER_PANEL);
	if (fRound && radius > 0)
		radius = std::min(64.0f, floorf((size.height + 1) / 2));
	if (radius != fRadius) {
		fRadius = radius;
		const bool lower = fFlat && (fLeftCorner > 0 || fRightCorner > 0);
		if (lower)
			set_lower_corners(this, fLeftCorner, fRightCorner);
		else
			set_window_corner_radius(this, radius);
		set_window_edge_line(this, edge_color(), radius > 0 || lower
			? sHighContrast ? 2 : 1 : 0);
	}
}


void
Panel::SetLowerCorners(float left, float right)
{
	if (left == fLeftCorner && right == fRightCorner)
		return;
	fLeftCorner = left;
	fRightCorner = right;
	// Place() sets them.
	fRadius = -1;
}


void
Panel::End()
{
	fMayEnd = true;
	Quit();
}


bool
Panel::QuitRequested()
{
	// The game's window closes first: it must save, and stop drawing.
	if (!fMayEnd)
		fOver.SendMessage(B_QUIT_REQUESTED);
	return fMayEnd;
}


void
Panel::DispatchMessage(BMessage* message, BHandler* handler)
{
	// Keys are for the tower, unless Tab or a click gave them to something
	// here. Not those with Command: a window takes a shortcut only from a key
	// of its own.
	if (fClose != 0 && !fMayEnd && message->what == B_QUIT_REQUESTED) {
		// The button in the tab; when the game quits it does not come here.
		fOver.SendMessage(fClose);
		return;
	}
	const bool command = (message->GetInt32("modifiers", 0) & B_COMMAND_KEY)
		!= 0;
	if (fKeys && !command && CurrentFocus() == NULL
		&& (message->what == B_KEY_DOWN || message->what == B_KEY_UP)) {
		fOver.SendMessage(message);
		return;
	}
	if (fPress != 0 && message->what == B_MOUSE_DOWN) {
		BView* view = dynamic_cast<BView*>(handler);
		while (view != NULL && view != fPressPlace)
			view = view->Parent();
		if (fPressPlace == NULL || view != NULL)
			fOver.SendMessage(fPress);
	}
	const int8 byte = message->GetInt8("byte", 0);
	const bool ends = message->what == B_KEY_DOWN && !command
		&& (byte == B_ESCAPE || (byte == B_ENTER && _Writes()));
	const bool click = message->what == B_MOUSE_UP;
	BWindow::DispatchMessage(message, handler);
	if (!fKeys)
		return;
	if (CurrentFocus() != NULL && (ends || (click && !_Writes())))
		CurrentFocus()->MakeFocus(false);
	if (fEnterGoesOn && ends && byte == B_ENTER)
		fOver.SendMessage(message);
	if (message->what == B_KEY_DOWN && byte == B_TAB)
		scroll_into_view(CurrentFocus());
	if ((ends || click) && !_Writes())
		fOver.SendMessage(kMsgPanelDone);
}


bool
Panel::_Writes() const
{
	return dynamic_cast<BTextView*>(CurrentFocus()) != NULL;
}


void
Panel::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case B_WINDOW_EFFECTS_CHANGED:
			PostMessage(message, fView);
			break;

		case B_COLORS_UPDATED:
		case B_FONTS_UPDATED:
		case B_THEME_CHANGED:
			// The theme may have other corners.
			BWindow::MessageReceived(message);
			fRadius = -1;
			Place(Frame().LeftTop(), Frame().Size());
			invalidate_all(fView);
			// Another font needs other sizes.
			fOver.SendMessage(kMsgPanelSized);
			break;

		case B_ABOUT_REQUESTED:
			be_app->PostMessage(B_ABOUT_REQUESTED);
			break;

		// From the controls to the game
		default:
			if (message->what >= 0x61000000 && !message->IsSystem()
				&& !message->IsReply()) {
				fOver.SendMessage(message);
			} else
				BWindow::MessageReceived(message);
			break;
	}
}
