/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A sheet of glass that floats over the tower.
 */


#include "Panel.h"

#include <ControlLook.h>
#include <GroupLayout.h>
#include <TextView.h>

#include <algorithm>
#include <math.h>

#include <ChromeView.h>
#include <WindowEffects.h>


using namespace BAppearanceKit;


static rgb_color
edge_color()
{
	const rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color color = make_color(255, 255, 255);
	color.alpha = panel.IsLight() ? 170 : 50;
	return color;
}


// The theme of the controls says whether cards have round corners
// (docs/LIBR5.md, "Following the controls").
static bool
has_round_cards()
{
	float left = 0;
	float top = 0;
	float right = 0;
	float bottom = 0;
	be_control_look->GetBackgroundInsets(BControlLook::B_MENU_BAR_BACKGROUND,
		0, left, top, right, bottom);
	return left > 6;
}


GlassLabel::GlassLabel(const char* text, bool quiet)
	:
	BStringView("label", text),
	fQuiet(quiet)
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
	if (fQuiet) {
		SetHighColor(mix_color(ui_color(B_PANEL_BACKGROUND_COLOR),
			ui_color(B_PANEL_TEXT_COLOR), 175));
		Invalidate();
	}
}


// #pragma mark - PanelView


class PanelView : public BChromeView {
public:
	PanelView(orientation direction, float spacing)
		:
		BChromeView("panel", direction, spacing)
	{
	}

	virtual void Draw(BRect updateRect)
	{
		// The compositor carries the line round the corners.
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		SetHighColor(edge_color());
		StrokeRect(Bounds());
		SetDrawingMode(B_OP_COPY);
	}
};


// #pragma mark - Panel


Panel::Panel(BWindow* over, const char* name, orientation direction,
	float spacing, bool round, bool keys)
	:
	BWindow(BRect(0, 0, 100, 40), name, B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_SUBSET_WINDOW_FEEL, B_NOT_MOVABLE | B_NOT_CLOSABLE
			| B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE
			| B_ASYNCHRONOUS_CONTROLS | (keys ? 0 : B_AVOID_FOCUS)),
	fOver(over),
	fRound(round),
	fKeys(keys),
	fGlass(false),
	fPress(0),
	fMayEnd(false),
	fRadius(-1)
{
	AddToSubset(over);
	set_window_glass(this, true);
	set_window_shadow(this, B_WINDOW_SHADOW_FULL);
	set_window_transition(this, B_SLIDE_NONE, 0, 120000, 90000);
	SetLayout(new BGroupLayout(B_VERTICAL, 0));
	fView = new PanelView(direction, spacing);
	GetLayout()->AddView(fView);
}


BGroupLayout*
Panel::Content()
{
	return fView->GroupLayout();
}


void
Panel::SetPressMessage(uint32 what)
{
	fPress = what;
}


void
Panel::Show()
{
	BWindow::Show();
	if (!fGlass && Lock()) {
		fGlass = true;
		set_chrome_glass(fView);
		Unlock();
	}
}


BSize
Panel::WantedSize(BSize most)
{
	const BSize wanted = GetLayout()->PreferredSize();
	return BSize(ceilf(std::min(wanted.width, most.width)),
		ceilf(std::min(wanted.height, most.height)));
}


void
Panel::Place(BPoint where, BSize size)
{
	const BRect frame = Frame();
	if (frame.LeftTop() != where)
		MoveTo(where);
	if (frame.Width() != size.width || frame.Height() != size.height)
		ResizeTo(size.width, size.height);
	const float unit = be_plain_font->Size() / 12;
	const float radius = fRound ? std::min(roundf(28 * unit),
			floorf((size.height + 1) / 2))
		: has_round_cards() ? roundf(18 * unit) : 0;
	if (radius != fRadius) {
		fRadius = radius;
		set_window_corner_radius(this, radius);
		set_window_edge_line(this, edge_color(), radius > 0 ? 1 : 0);
	}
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
	// Keys that nobody writes with here are for the tower.
	if (fKeys && (message->what == B_KEY_DOWN || message->what == B_KEY_UP)
		&& dynamic_cast<BTextView*>(CurrentFocus()) == NULL) {
		fOver.SendMessage(message);
		return;
	}
	if (fPress != 0 && message->what == B_MOUSE_DOWN)
		fOver.SendMessage(fPress);
	BWindow::DispatchMessage(message, handler);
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
			// The theme may have other corners.
			BWindow::MessageReceived(message);
			fRadius = -1;
			Place(Frame().LeftTop(), Frame().Size());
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
