/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How fast the time goes: a button with a menu, and a picture for each speed.
 */


#include "SpeedControl.h"

#include "GlassTiles.h"
#include "IconButton.h"
#include "Panel.h"

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <PopUpMenu.h>

#include <algorithm>
#include <math.h>

#include <R5UI.h>
#include <Themes.h>



#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SpeedControl"


// With a font of 12
static const float kIconSide = 20;
static const float kWidth = 54;
static const float kHeight = 34;

static const uint32 kMsgPicked = 'pick';
static const uint32 kMsgMenuGone = 'gone';


static const char*
speed_name(int32 speed)
{
	static const char* const kNames[SpeedControl::kSpeeds] = {
		B_TRANSLATE_MARK("Pause (Space)"),
		B_TRANSLATE_MARK("Normal speed"),
		B_TRANSLATE_MARK("2 times as fast"),
		B_TRANSLATE_MARK("3 times as fast"),
		B_TRANSLATE_MARK("5 times as fast"),
		B_TRANSLATE_MARK("10 times as fast")
	};
	return B_TRANSLATE_NOCOLLECT(kNames[speed]);
}


static float
icon_side()
{
	return roundf(kIconSide * be_plain_font->Size() / 12);
}


// A speed with its picture before the words
class SpeedItem : public BMenuItem {
public:
	SpeedItem(int32 speed, const BBitmap* picture, float scale,
		BMessage* message)
		:
		BMenuItem(speed_name(speed), message),
		fScale(scale)
	{
		// The control may go before the menu does.
		if (picture != NULL)
			fPicture.reset(new BBitmap(picture));
	}

protected:
	virtual void GetContentSize(float* _width, float* _height)
	{
		BMenuItem::GetContentSize(_width, _height);
		*_width += _Room();
		*_height = std::max(*_height, icon_side());
	}

	virtual void DrawContent()
	{
		BMenu* const menu = Menu();
		const BPoint at = ContentLocation();
		const float side = icon_side();
		const float high = Frame().Height() + 1;
		if (fPicture != NULL) {
			menu->PushState();
			menu->SetDrawingMode(B_OP_ALPHA);
			menu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
			menu->SetOrigin(roundf(at.x),
				roundf(Frame().top + (high - side) / 2));
			GlassTiles::draw_frame(menu, fPicture.get(), fScale);
			menu->PopState();
		}
		font_height height;
		menu->GetFontHeight(&height);
		menu->MovePenTo(at.x + _Room(), roundf(Frame().top + (high
			- height.ascent - height.descent) / 2));
		BMenuItem::DrawContent();
	}

private:
	float _Room() const
	{
		return icon_side() + roundf(8 * be_plain_font->Size() / 12);
	}

	std::unique_ptr<BBitmap>	fPicture;
	const float					fScale;
};


// It says when it closes.
class SpeedMenu : public BPopUpMenu {
public:
	SpeedMenu(BHandler* owner)
		:
		BPopUpMenu("speeds", false, false),
		fOwner(owner)
	{
	}

	virtual void DetachedFromWindow()
	{
		BPopUpMenu::DetachedFromWindow();
		fOwner.SendMessage(kMsgMenuGone);
	}

private:
	const BMessenger			fOwner;
};


SpeedControl::SpeedControl(BMessage* message)
	:
	BControl("speed", "", message, B_WILL_DRAW),
	fScale(1),
	fInside(false),
	fOpen(false)
{
	SetToolTip(B_TRANSLATE("Speed"));
}


void
SpeedControl::AttachedToWindow()
{
	BControl::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	_MakePictures();
}


void
SpeedControl::MessageReceived(BMessage* message)
{
	if (message->what == kMsgPicked) {
		SetValue(message->GetInt32("speed", Value()));
		Invoke();
		return;
	}
	if (message->what == kMsgMenuGone) {
		fOpen = false;
		return;
	}
	BControl::MessageReceived(message);
	if (message->what == B_FONTS_UPDATED) {
		InvalidateLayout();
		_MakePictures();
	} else if (message->what == B_SCREEN_CHANGED)
		_MakePictures();
}


// Not over its own menu
bool
SpeedControl::GetToolTipAt(BPoint point, BToolTip** _tip)
{
	return !fOpen && BControl::GetToolTipAt(point, _tip);
}


BSize
SpeedControl::MinSize()
{
	const float unit = be_plain_font->Size() / 12;
	return BSize(roundf(kWidth * unit) - 1, roundf(kHeight * unit) - 1);
}


BSize
SpeedControl::PreferredSize()
{
	return MinSize();
}


BSize
SpeedControl::MaxSize()
{
	return MinSize();
}


void
SpeedControl::_MakePictures()
{
	if (Window() == NULL)
		return;
	if (r5_window_scale(Window(), &fScale) != B_OK || fScale <= 0)
		fScale = 1;
	for (int32 i = 0; i < kSpeeds; i++) {
		static const IconName kIcons[kSpeeds] = { kIconPause, kIconSpeed1,
			kIconSpeed2, kIconSpeed3, kIconSpeed5, kIconSpeed10 };
		fPictures[i].reset(icon_bitmap(kIcons[i],
			roundf(icon_side() * fScale)));
	}
	Invalidate();
}


void
SpeedControl::Draw(BRect updateRect)
{
	const float unit = be_plain_font->Size() / 12;
	const BRect bounds = Bounds();
	const float middle = (bounds.Height() + 1) / 2;
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	if (fInside) {
		rgb_color face = panel_text_color();
		face.alpha = 24;
		SetHighColor(face);
		const float radius = BAppearanceKit::theme_corner_radius(
			BAppearanceKit::B_THEME_CORNER_CONTROL) > 0 ? middle : 0;
		r5_fill_round_rect(this, bounds, radius, radius);
	}
	const float side = icon_side();
	const float left = roundf(9 * unit);
	const int32 speed = std::max((int32)0, std::min(kSpeeds - 1, Value()));
	if (has_high_contrast())
		_DrawShape(left + side / 2, middle);
	else if (fPictures[speed] != NULL) {
		PushState();
		SetOrigin(left, roundf(middle - side / 2));
		GlassTiles::draw_frame(this, fPictures[speed].get(), fScale);
		PopState();
	}
	// It opens.
	const float x = roundf(bounds.right - 14 * unit);
	SetHighColor(panel_text_color());
	SetPenSize(std::max(1.0f, 1.6f * unit));
	SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	StrokeLine(BPoint(x - 4 * unit, middle - 2 * unit),
		BPoint(x, middle + 2 * unit));
	StrokeLine(BPoint(x, middle + 2 * unit),
		BPoint(x + 4 * unit, middle - 2 * unit));
	PopState();
}


// In one color: the icons have colors of their own.
void
SpeedControl::_DrawShape(float x, float y)
{
	const float unit = be_plain_font->Size() / 12;
	const float high = roundf(5 * unit);
	const int32 speed = Value();
	SetHighColor(panel_text_color());
	if (speed <= 0) {
		const float bar = roundf(3 * unit);
		const float gap = roundf(1.5f * unit);
		FillRect(BRect(x - gap - bar, y - high, x - gap - 1, y + high - 1));
		FillRect(BRect(x + gap, y - high, x + gap + bar - 1, y + high - 1));
		return;
	}
	// One arrow, two or three; the fastest two have a line behind them.
	const int arrows = speed <= 3 ? speed : speed - 2;
	const float line = speed > 3 ? roundf(3 * unit) : 0;
	const float arrow = roundf((speed == 1 ? 9 : speed <= 3 ? 7.5f : 6)
		* unit);
	const float left = x - roundf((arrows * arrow + line) / 2);
	if (line > 0) {
		const float at = left + arrows * arrow + 1;
		FillRect(BRect(at, y - high, at + line - 2, y + high - 1));
	}
	for (int i = 0; i < arrows; i++) {
		FillTriangle(BPoint(left + i * arrow, y - high),
			BPoint(left + i * arrow, y + high - 1),
			BPoint(left + (i + 1) * arrow - 1, y - 0.5f));
	}
}


void
SpeedControl::_ShowMenu()
{
	SpeedMenu* const menu = new SpeedMenu(this);
	fOpen = true;
	for (int32 i = 0; i < kSpeeds; i++) {
		BMessage* const message = new BMessage(kMsgPicked);
		message->AddInt32("speed", i);
		SpeedItem* const item = new SpeedItem(i, fPictures[i].get(), fScale,
			message);
		item->SetMarked(i == Value());
		menu->AddItem(item);
	}
	menu->SetTargetForItems(this);
	menu->SetAsyncAutoDestruct(true);
	const BRect frame = ConvertToScreen(Bounds());
	menu->Go(frame.LeftBottom() + BPoint(0, 4), true, false, frame, true);
}


void
SpeedControl::MouseDown(BPoint where)
{
	HideToolTip();
	_ShowMenu();
}


void
SpeedControl::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	const bool inside = transit != B_EXITED_VIEW && transit != B_OUTSIDE_VIEW
		&& drag == NULL;
	if (inside != fInside) {
		fInside = inside;
		Invalidate();
	}
	BControl::MouseMoved(where, transit, drag);
}
