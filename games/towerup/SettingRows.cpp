/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "SettingRows.h"

#include <Button.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SpaceLayoutItem.h>
#include <Window.h>

#include <algorithm>
#include <math.h>

#include <R5UI.h>

#include "Panel.h"


enum {
	kMsgShowMenu = 'shmn',
	kMsgChoose = 'chos'
};

static const float kRowHeight = 32;		// with a font of 12


static float
row_height()
{
	return roundf(kRowHeight * be_plain_font->Size() / 12);
}


// In the middle of the row, and cut off when it does not fit
static void
draw_title(BView* view, const BString& title, float right)
{
	font_height height;
	be_plain_font->GetHeight(&height);
	view->SetFont(be_plain_font);
	view->SetHighColor(panel_text_color());
	BString text(title);
	view->TruncateString(&text, B_TRUNCATE_END, right);
	view->DrawString(text, BPoint(0, roundf((view->Bounds().Height() + 1
		+ height.ascent - height.descent) / 2)));
}


// #pragma mark - SwitchRow


SwitchRow::SwitchRow(const char* title, const char* note, BMessage* message)
	:
	BControl("switch", title, message, B_WILL_DRAW | B_NAVIGABLE),
	fTitle(title),
	fNote(note)
{
}


void
SwitchRow::AttachedToWindow()
{
	BControl::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
SwitchRow::SetSizes(float width)
{
	font_height height;
	be_plain_font->GetHeight(&height);
	SetExplicitSize(BSize(width - 1, fNote.IsEmpty() ? row_height() - 1
		: 2 * ceilf(height.ascent + height.descent + height.leading) + 3));
}


void
SwitchRow::Draw(BRect updateRect)
{
	const float unit = be_plain_font->Size() / 12;
	const BRect bounds = Bounds();
	font_height height;
	be_plain_font->GetHeight(&height);
	const float line = ceilf(height.ascent + height.descent + height.leading);
	SetDrawingMode(B_OP_OVER);
	if (fNote.IsEmpty())
		draw_title(this, fTitle, bounds.right - roundf(44 * unit));
	else {
		SetFont(be_bold_font);
		SetHighColor(panel_text_color());
		DrawString(fTitle, BPoint(0, 2 + ceilf(height.ascent)));
		SetFont(be_plain_font);
		SetHighColor(quiet_text_color());
		DrawString(fNote, BPoint(0, 2 + line + ceilf(height.ascent)));
	}

	// Round in every theme: the knob slides.
	const float wide = roundf(34 * unit);
	const float high = roundf(20 * unit);
	BRect track(0, 0, wide - 1, high - 1);
	track.OffsetTo(bounds.right - wide - 2,
		floorf((bounds.Height() + 1 - high) / 2));
	const bool on = Value() == B_CONTROL_ON;
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	rgb_color ground = on ? panel_accent_color() : panel_text_color();
	if (!on)
		ground.alpha = 110;
	SetHighColor(ground);
	r5_fill_round_rect(this, track, high / 2, high / 2);
	const float edge = roundf(2 * unit);
	const float side = high - 2 * edge;
	BRect knob(0, 0, side - 1, side - 1);
	knob.OffsetTo(on ? track.right - edge - side + 1 : track.left + edge,
		track.top + edge);
	SetHighColor(on ? r5_label_color_on(panel_accent_color())
		: make_color(255, 255, 255));
	r5_fill_ellipse(this, knob);
	SetDrawingMode(B_OP_COPY);
	if (IsFocus())
		draw_ring(this, track.InsetByCopy(-3, -3), high / 2 + 3);
}


void
SwitchRow::MouseDown(BPoint where)
{
	_Turn();
}


void
SwitchRow::KeyDown(const char* bytes, int32 count)
{
	if (bytes[0] == B_SPACE || bytes[0] == B_ENTER)
		_Turn();
	else
		BControl::KeyDown(bytes, count);
}


void
SwitchRow::MakeFocus(bool focus)
{
	BControl::MakeFocus(focus);
	Invalidate();
}


void
SwitchRow::_Turn()
{
	SetValue(Value() == B_CONTROL_ON ? B_CONTROL_OFF : B_CONTROL_ON);
	if (Message() != NULL)
		Invoke();
}


// #pragma mark - SliderRow


SliderRow::SliderRow(const char* title, BMessage* message)
	:
	BControl("slider", title, message, B_WILL_DRAW | B_NAVIGABLE),
	fTitle(title),
	fSlider(100),
	fPulls(false)
{
}


void
SliderRow::AttachedToWindow()
{
	BControl::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
SliderRow::SetSizes(float width, float slider)
{
	fSlider = slider;
	SetExplicitSize(BSize(width - 1, row_height() - 1));
}


// Of the knob
float
SliderRow::_Side() const
{
	return roundf(16 * be_plain_font->Size() / 12);
}


void
SliderRow::Draw(BRect updateRect)
{
	const float unit = be_plain_font->Size() / 12;
	const BRect bounds = Bounds();
	const float left = bounds.right + 1 - fSlider;
	SetDrawingMode(B_OP_OVER);
	draw_title(this, fTitle, left - roundf(8 * unit));

	const float side = _Side();
	const float middle = (bounds.Height() + 1) / 2;
	const float thick = roundf(4 * unit);
	// Not at the very edge: the ring of the keyboard goes round the knob.
	BRect bar(left, roundf(middle - thick / 2), bounds.right - 3, 0);
	bar.bottom = bar.top + thick - 1;
	const float at = roundf(left + (bar.Width() + 1 - side) * Value() / 100);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	rgb_color ground = panel_text_color();
	ground.alpha = 110;
	SetHighColor(ground);
	r5_fill_round_rect(this, bar, thick / 2, thick / 2);
	SetHighColor(panel_accent_color());
	if (Value() > 0) {
		r5_fill_round_rect(this, BRect(bar.left, bar.top, at + side / 2,
			bar.bottom), thick / 2, thick / 2);
	}
	BRect knob(at, roundf(middle - side / 2), at + side - 1, 0);
	knob.bottom = knob.top + side - 1;
	SetHighColor(0, 0, 0, 90);
	r5_fill_ellipse(this, knob);
	SetHighColor(255, 255, 255);
	r5_fill_ellipse(this, knob.InsetByCopy(1, 1));
	SetDrawingMode(B_OP_COPY);
	if (IsFocus())
		draw_ring(this, knob.InsetByCopy(-3, -3), side / 2 + 3);
}


void
SliderRow::MouseDown(BPoint where)
{
	if (where.x < Bounds().right + 1 - fSlider - _Side() / 2)
		return;
	fPulls = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	_SetAt(where.x);
}


void
SliderRow::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	if (Window()->CurrentMessage()->GetInt32("buttons",
			B_PRIMARY_MOUSE_BUTTON) == 0) {
		fPulls = false;		// the release got lost
	}
	if (fPulls)
		_SetAt(where.x);
}


void
SliderRow::MouseUp(BPoint where)
{
	fPulls = false;
}


void
SliderRow::_SetAt(float x)
{
	const float side = _Side();
	const float room = fSlider - 3 - side;
	if (room <= 0)
		return;
	const float left = Bounds().right + 1 - fSlider;
	_Change((int32)roundf(100 * (x - left - side / 2) / room));
}


void
SliderRow::_Change(int32 value)
{
	value = std::max((int32)0, std::min((int32)100, value));
	if (value == Value())
		return;
	SetValue(value);
	Invoke();
}


void
SliderRow::KeyDown(const char* bytes, int32 count)
{
	switch (bytes[0]) {
		case B_LEFT_ARROW:
		case B_DOWN_ARROW:
			_Change(Value() - 5);
			break;
		case B_RIGHT_ARROW:
		case B_UP_ARROW:
			_Change(Value() + 5);
			break;
		case B_HOME:
			_Change(0);
			break;
		case B_END:
			_Change(100);
			break;
		default:
			BControl::KeyDown(bytes, count);
			break;
	}
}


void
SliderRow::MakeFocus(bool focus)
{
	BControl::MakeFocus(focus);
	Invalidate();
}


// #pragma mark - MenuRow


MenuRow::MenuRow(const char* title, const BMessage& message)
	:
	BGroupView(B_HORIZONTAL, 0),
	fMessage(message),
	fTarget(NULL),
	fValue(0)
{
	GlassLabel* const label = new GlassLabel(title);
	label->SetTruncation(B_TRUNCATE_END);
	label->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
	fButton = new BButton("menu", "", new BMessage(kMsgShowMenu));
	fButton->SetBehavior(BButton::B_POP_UP_BEHAVIOR);
	fButton->SetPopUpMessage(new BMessage(kMsgShowMenu));
	// All the room beside the button: glue would take half of it.
	label->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	GroupLayout()->AddView(label, 1);
	GroupLayout()->AddView(fButton, 0);
}


void
MenuRow::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fButton->SetTarget(this);
}


void
MenuRow::SetSizes(float width, float menu)
{
	SetExplicitSize(BSize(width - 1, row_height() - 1));
	fButton->SetExplicitSize(BSize(menu - 1, B_SIZE_UNSET));
}


void
MenuRow::AddChoice(const char* label, int32 value)
{
	fChoices.push_back({ label, value });
	_ShowLabel();
}


void
MenuRow::SetChoice(int32 value, const char* label)
{
	for (Choice& choice : fChoices) {
		if (choice.value == value)
			choice.label = label;
	}
	_ShowLabel();
}


void
MenuRow::SetValue(int32 value)
{
	fValue = value;
	_ShowLabel();
}


void
MenuRow::_ShowLabel()
{
	for (const Choice& choice : fChoices) {
		if (choice.value == fValue)
			fButton->SetLabel(choice.label);
	}
}


void
MenuRow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgShowMenu) {
		BPopUpMenu* const menu = new BPopUpMenu("choices");
		for (const Choice& choice : fChoices) {
			BMessage* const choose = new BMessage(kMsgChoose);
			choose->AddInt32("value", choice.value);
			BMenuItem* const item = new BMenuItem(choice.label, choose);
			item->SetMarked(choice.value == fValue);
			menu->AddItem(item);
		}
		menu->SetTargetForItems(this);
		menu->SetAsyncAutoDestruct(true);
		const BRect frame = fButton->ConvertToScreen(fButton->Bounds());
		menu->Go(frame.LeftBottom() + BPoint(0, 2), true, false, frame, true);
	} else if (message->what == kMsgChoose) {
		SetValue(message->GetInt32("value", 0));
		BMessage chosen(fMessage);
		chosen.AddInt32("be:value", fValue);
		if (fTarget != NULL && Window() != NULL)
			Window()->PostMessage(&chosen, fTarget);
	} else
		BGroupView::MessageReceived(message);
}
