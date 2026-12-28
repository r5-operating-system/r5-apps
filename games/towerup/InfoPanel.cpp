/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The column at the right: how the tower does, or what was clicked.
 */


#include "InfoPanel.h"

#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <Clipboard.h>
#include <GridView.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SpaceLayoutItem.h>
#include <StringFormat.h>
#include <StringView.h>
#include <TextView.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <memory>
#include <set>
#include <stdio.h>
#include <string.h>

#include <AccentButton.h>
#include <ChoiceCard.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <Themes.h>
#include <SegmentedControl.h>
#include <TextField.h>
#include <ToolButton.h>
#include <WindowEffects.h>
#include <ChromeView.h>

#include "Chosen.h"
#include "GlassTiles.h"
#include "PageViews.h"
#include "Panel.h"
#include "People.h"
#include "PictureBits.h"
#include "PlayTexts.h"
#include "SettingRows.h"
#include "Texts.h"
#include "TowerView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "InfoPanel"


using BAppearanceKit::BAccentButton;
using BAppearanceKit::BChoiceCard;
using BAppearanceKit::BTextField;


enum {
	kMsgAgain = 'agan',
	kMsgRent = 'rent',
	kMsgSetRent = 'srnt',
	kMsgRemodel = 'rmdl',
	kMsgWork = 'work',
	kMsgStyle = 'styl',
	kMsgEverywhere = 'evry',
	kMsgStartWork = 'stwk',
	kMsgLeaveWork = 'lvwk',
	kMsgStopPlan = 'stpl',
	kMsgOpenFind = 'opfd',
	kMsgSellGold = 'gold',
	kMsgFilm = 'film',
	kMsgGrandFilm = 'gflm',
	kMsgRenew = 'rnew',
	kMsgMoreCars = 'car+',
	kMsgFewerCars = 'car-',
	kMsgCarHome = 'chom',
	kMsgSetHome = 'shom',
	kMsgRiders = 'ridr',
	kMsgDays = 'days',
	kMsgPlan = 'plan',
	kMsgFirst = 'frst',
	kMsgLonger = 'lngr',
	kMsgTrack = 'trck',
	kMsgRepair = 'rpar',
	kMsgStop = 'stop',
	kMsgFollow = 'folw',
	kMsgName = 'name',
	kMsgBack = 'back',
	kMsgProgram = 'prgm',
	kMsgPlay = 'play',
	kMsgReviews = 'rvws',
	kMsgCharacter = 'chrc',
	kMsgChooseCharacter = 'chch',
	kMsgSearch = 'srch',
	kMsgChosen = 'chos',		// someone in the list
	kMsgShowChosen = 'shch',
	kMsgSearched = 'schd',		// Enter in the field
	kMsgFollowChosen = 'flch',
	kMsgTask = 'task',
	kMsgSwapTask = 'swtk',
	kMsgTasksOn = 'tkon'
};

// The lines with a value
enum {
	kLinePeople = 0,
	kLineNext,
	kLineIncome,
	kLineHomes,
	kLineOffices,
	kLineHotels,
	kLineFood,
	kLineShops,
	kLineFun,
	kLineBuilding,
	kLineUpkeep,
	kLineEnergy,
	kLineOther,
	kLineGas,
	kLinePower,
	kLineSun,
	kLineWind,
	kLineWait,
	kLineClean,
	kLineState,
	kLineSince,
	kLineEarned,
	kLineToday,
	kLineYesterday,
	kLineMood,
	kLineFilm,
	kLineCars,
	kLineCarried,
	kLineWaited,
	kLineWaiting,
	kLineWho,
	kLineDoing,
	kLineBusiest,
	kLinePlatform,
	kLineTracks,
	kLineParked,
	kLineLoad,
	kLineMechanic,
	kLineRuns,
	kLineServed,
	kLineStars,
	kLineCharacter,
	kLineHeight,
	kLineRating,
	kLineClass,
	kLineRooms,
	kLineWalks,
	kLineLast = 100
		// more, for the same in the last season
};

// Below these a bar is red, and from them it is green; words go with it.
static const float kPoorMood = 0.45f;
static const float kGoodMood = 0.65f;
static const float kPicture = 104;		// high
static const int kMostPeople = 8;
static const size_t kMostFound = 8;
static const size_t kFewReviews = 3;


static float
panel_width()
{
	return page_width();
}


// The text on lines that fit in the panel
static BString
wrapped_text(const char* text)
{
	return wrapped_text(text, panel_width());
}


// #pragma mark - PageButton


// Tab reaches it, which it does not in a toolbar.
class PageButton : public PanelToolButton {
public:
	using PanelToolButton::PanelToolButton;

	virtual void AttachedToWindow()
	{
		BToolButton::AttachedToWindow();
		SetFlags(Flags() | B_NAVIGABLE);
	}

	virtual void MakeFocus(bool focus)
	{
		BToolButton::MakeFocus(focus);
		Invalidate();
	}

	virtual void KeyDown(const char* bytes, int32 count)
	{
		if (bytes[0] != B_SPACE && bytes[0] != B_ENTER) {
			BToolButton::KeyDown(bytes, count);
			return;
		}
		if (!IsEnabled())
			return;
		if (IsToggle())
			SetValue(Value() == B_CONTROL_ON ? B_CONTROL_OFF : B_CONTROL_ON);
		Invoke();
	}

	virtual void Draw(BRect updateRect)
	{
		BToolButton::Draw(updateRect);
		if (IsFocus()) {
			draw_ring(this, Bounds(), BAppearanceKit::theme_corner_radius(
				BAppearanceKit::B_THEME_CORNER_CONTROL));
		}
	}
};


// A name that leads to another page: at the left, and cut off when it is
// longer than there is room for.
static PageButton*
make_link(const char* name, const char* label, BMessage* message, float width)
{
	// BToolButton has 6 at both sides of its label.
	const float edges = ceilf(be_plain_font->Size()) + 2;
	BString text(label);
	be_plain_font->TruncateString(&text, B_TRUNCATE_END, width - edges);
	PageButton* const button = new PageButton(name, text, message);
	if (text != label)
		button->SetToolTip(label);
	button->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT,
		B_ALIGN_VERTICAL_UNSET));
	return button;
}


// Two columns that fill the page
class LinkGrid : public BGridView {
public:
	LinkGrid()
		:
		BGridView(4, 2),
		fCount(0)
	{
		for (int i = 0; i < 2; i++) {
			GridLayout()->SetMinColumnWidth(i, Width());
			GridLayout()->SetMaxColumnWidth(i, Width());
		}
	}

	static float Width()
	{
		return floorf((panel_width() - 3) / 2) - 1;
	}

	void Add(PageButton* button)
	{
		GridLayout()->AddView(button, fCount % 2, fCount / 2);
		fCount++;
	}

	int Count() const { return fCount; }

private:
	int			fCount;
};


// #pragma mark - BarView


class BarView : public BView {
public:
	BarView()
		:
		BView("bar", B_WILL_DRAW),
		fValue(0),
		fColor(panel_accent_color())
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitSize(BSize(panel_width(),
			roundf(be_plain_font->Size() * 0.6f) - 1));
	}

	void Set(float value, rgb_color color)
	{
		value = std::max(0.0f, std::min(1.0f, value));
		if (fabsf(value - fValue) < 0.004f && color == fColor)
			return;
		fValue = value;
		fColor = color;
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		BRect bounds = Bounds();
		const float radius = BAppearanceKit::theme_corner_radius(
				BAppearanceKit::B_THEME_CORNER_CONTROL) > 0
			? (bounds.Height() + 1) / 2 : 0;
		rgb_color ground = panel_text_color();
		ground.alpha = 40;
		SetHighColor(ground);
		r5_fill_round_rect(this, bounds, radius, radius);
		bounds.right = roundf(bounds.Width() * fValue);
		if (bounds.Width() >= 2 * radius) {
			SetHighColor(fColor);
			r5_fill_round_rect(this, bounds, radius, radius);
		}
	}

private:
	float		fValue;
	rgb_color	fColor;
};


// #pragma mark - DaysView


// Customers on the last days: a bar for each, and red for one with too few
class DaysView : public BView {
public:
	enum {
		kDays = 6
	};

	DaysView()
		:
		BView("days", B_WILL_DRAW),
		fValues(),
		fEnded(false)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitSize(BSize(panel_width(),
			roundf(be_plain_font->Size() * 5.2f) - 1));
	}

	// The last one is today, which may not have ended yet.
	void Set(const int* values, bool ended)
	{
		if (ended == fEnded && std::equal(values, values + kDays, fValues))
			return;
		std::copy(values, values + kDays, fValues);
		fEnded = ended;
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		const float unit = be_plain_font->Size() / 12;
		const float gap = roundf(6 * unit);
		const float wide = (Bounds().Width() + 1 + gap) / kDays;
		const float text = roundf(16 * unit);
		const float high = Bounds().Height() + 1 - text;
		const float radius = BAppearanceKit::theme_corner_radius(
				BAppearanceKit::B_THEME_CORNER_CONTROL) > 0
			? roundf(2 * unit) : 0;
		const int most = std::max(20, *std::max_element(fValues,
			fValues + kDays));
		SetDrawingMode(B_OP_OVER);
		for (int i = 0; i < kDays; i++) {
			const float left = roundf(i * wide);
			const float right = roundf((i + 1) * wide) - gap - 1;
			const bool few = fValues[i] < World::kFewCustomers
				&& (i < kDays - 1 || fEnded);
			SetHighColor(few ? bad_color()
				: panel_accent_color());
			r5_fill_round_rect(this, BRect(left, high - 1 - std::max(
				roundf(2 * unit), roundf((high - 2) * fValues[i] / most)),
				right, high - 1), radius, radius);
			const BString number(number_text(fValues[i]));
			SetHighColor(panel_text_color());
			DrawString(number, BPoint(roundf((left + right
				- StringWidth(number)) / 2), Bounds().bottom
					- roundf(3 * unit)));
		}
	}

private:
	int			fValues[kDays];
	bool		fEnded;
};


// #pragma mark - BitmapView


// A picture at the size of the view, 1:1 on the screen
class BitmapView : public BView {
public:
	BitmapView(float width, float height)
		:
		BView("picture", B_WILL_DRAW)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitSize(BSize(width - 1, height - 1));
	}

	virtual void Draw(BRect updateRect)
	{
		if (fBitmap == NULL) {
			SetHighColor(188, 214, 236);
			FillRect(updateRect);
			return;
		}
		float scale = 1;
		if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
			scale = 1;
		GlassTiles::draw_frame(this, fBitmap.get(), scale);
	}

	void SetBitmap(BBitmap* bitmap)
	{
		fBitmap.reset(bitmap);
		Invalidate();
	}

private:
	std::unique_ptr<BBitmap>	fBitmap;
};


// #pragma mark - FloorGrid


// The floors of a shaft; those in the accent color are stops.
class FloorGrid : public BView {
public:
	FloorGrid(const Lift& lift)
		:
		BView("floors", B_WILL_DRAW | B_NAVIGABLE),
		fPress(-1),
		fAt(0),
		fOn(false)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		for (int floor = lift.top; floor >= lift.bottom; floor--) {
			if (lift.kind != kExpressLift || floor <= 0 || floor % 15 == 0)
				fFloors.push_back(floor);
		}
		fWidth = floorf((panel_width() + 1) / kColumns);
		fHeight = roundf(be_plain_font->Size() * 1.9f);
		const int rows = (fFloors.size() + kColumns - 1) / kColumns;
		SetExplicitSize(BSize(panel_width(), rows * fHeight - 1));
		SetFont(be_plain_font);
		SetFontSize(roundf(be_plain_font->Size() * 0.92f));
		Set(lift);
	}

	void Set(const Lift& lift)
	{
		std::set<int> stops;
		for (const int floor : fFloors) {
			if (lift.StopsAt(floor))
				stops.insert(floor);
		}
		if (stops != fStops) {
			fStops = stops;
			Invalidate();
		}
	}

	virtual void Draw(BRect updateRect)
	{
		const rgb_color accent = panel_accent_color();
		font_height height;
		GetFontHeight(&height);
		SetDrawingMode(B_OP_OVER);
		for (size_t i = 0; i < fFloors.size(); i++) {
			const bool on = fStops.count(fFloors[i]) > 0;
			const BRect frame = _Frame(i);
			rgb_color face = on ? accent : panel_text_color();
			face.alpha = on ? 255 : 24;
			SetHighColor(face);
			const float corner = BAppearanceKit::theme_corner_radius(
					BAppearanceKit::B_THEME_CORNER_CONTROL) > 0
				? frame.Height() / 2 : 0;
			r5_fill_round_rect(this, frame, corner, corner);
			SetHighColor(on ? r5_label_color_on(accent) : quiet_text_color());
			BString number;
			number << fFloors[i];
			DrawString(number, BPoint(roundf((frame.left + frame.right
					- StringWidth(number)) / 2),
				roundf((frame.top + frame.bottom + height.ascent
					- height.descent) / 2)));
			if (IsFocus() && (int)i == fAt)
				draw_ring(this, frame, corner);
		}
	}

	virtual void MakeFocus(bool focus)
	{
		BView::MakeFocus(focus);
		Invalidate();
	}

	virtual void KeyDown(const char* bytes, int32 count)
	{
		const int step = bytes[0] == B_LEFT_ARROW ? -1
			: bytes[0] == B_RIGHT_ARROW ? 1
			: bytes[0] == B_UP_ARROW ? -kColumns
			: bytes[0] == B_DOWN_ARROW ? kColumns : 0;
		if (step != 0) {
			if (fAt + step >= 0 && fAt + step < (int)fFloors.size())
				fAt += step;
			Invalidate();
		} else if (bytes[0] == B_SPACE || bytes[0] == B_ENTER) {
			fOn = fStops.count(fFloors[fAt]) == 0;
			fPress = -1;
			_Set(fAt);
			fPress = -1;
		} else
			BView::KeyDown(bytes, count);
	}

	virtual void MouseDown(BPoint where)
	{
		const int at = _At(where);
		if (at < 0)
			return;
		SetMouseEventMask(B_POINTER_EVENTS);
		fOn = fStops.count(fFloors[at]) == 0;
		fPress = -1;
		_Set(at);
	}

	// Along several floors at once
	virtual void MouseMoved(BPoint where, uint32, const BMessage*)
	{
		if (Window()->CurrentMessage()->GetInt32("buttons",
				B_PRIMARY_MOUSE_BUTTON) == 0) {
			fPress = -1;		// the release got lost
		}
		if (fPress >= 0)
			_Set(_At(where));
	}

	virtual void MouseUp(BPoint)
	{
		fPress = -1;
	}

private:
	enum { kColumns = 6 };

	BRect _Frame(int at) const
	{
		const float left = at % kColumns * fWidth;
		const float top = at / kColumns * fHeight;
		return BRect(left, top, left + fWidth - 4, top + fHeight - 4);
	}

	int _At(BPoint where) const
	{
		if (where.x < 0 || where.y < 0 || where.x >= kColumns * fWidth)
			return -1;
		const int at = (int)(where.y / fHeight) * kColumns
			+ (int)(where.x / fWidth);
		return at < (int)fFloors.size() ? at : -1;
	}

	void _Set(int at)
	{
		if (at < 0 || at == fPress)
			return;
		fPress = at;
		BMessage message(kMsgStop);
		message.AddInt32("floor", fFloors[at]);
		message.AddBool("on", fOn);
		BMessenger(Parent()).SendMessage(&message);
	}

	std::vector<int>	fFloors;
	std::set<int>		fStops;
	float				fWidth;
	float				fHeight;
	int					fPress;
	int					fAt;		// of the keyboard
	bool				fOn;
};


// #pragma mark - PlanView


// How many cars work in each part of the day: a column for each
class PlanView : public BView {
public:
	PlanView()
		:
		BView("plan", B_WILL_DRAW | B_NAVIGABLE),
		fPlan(),
		fCars(0),
		fNow(-1),
		fAt(0),
		fPressed(false)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetFont(be_plain_font);
		SetFontSize(roundf(be_plain_font->Size() * 0.83f));
		fRow = roundf(be_plain_font->Size() * 0.75f);
		SetExplicitSize(BSize(panel_width(), kMostCars * fRow
			+ roundf(be_plain_font->Size() * 1.5f)));
		SetToolTip(B_TRANSLATE("Cars in service at each time of day"));
	}

	void Set(const uint8_t plan[kDayParts], int cars, int now)
	{
		bool same = cars == fCars && now == fNow;
		for (int i = 0; i < kDayParts; i++) {
			same = same && fPlan[i] == plan[i];
			fPlan[i] = plan[i];
		}
		fCars = cars;
		fNow = now;
		if (!same)
			Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		const rgb_color accent = panel_accent_color();
		const float wide = (panel_width() + 1) / kDayParts;
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		font_height height;
		GetFontHeight(&height);
		for (int part = 0; part < kDayParts; part++) {
			for (int car = 0; car < kMostCars; car++) {
				const bool works = car < std::min(fCars, (int)fPlan[part]);
				rgb_color color = works ? accent
					: panel_text_color();
				color.alpha = works ? 255 : car < fCars ? 48 : 16;
				SetDrawingMode(B_OP_ALPHA);
				SetHighColor(color);
				const float bottom = (kMostCars - car) * fRow;
				FillRect(BRect(roundf(part * wide), bottom - fRow + 1,
					roundf((part + 1) * wide) - 4, bottom - 1));
			}
			SetDrawingMode(B_OP_OVER);
			SetHighColor(part == fNow ? panel_text_color()
				: quiet_text_color());
			// The start of the part
			static const char* const kStarts[] = { "0", "6:30", "9:30",
				"11:40", "14", "16:40" };
			DrawString(kStarts[part], BPoint(roundf(part * wide),
				Bounds().bottom - ceilf(height.descent)));
		}
		if (IsFocus()) {
			draw_ring(this, BRect(roundf(fAt * wide), 0,
				roundf((fAt + 1) * wide) - 4, kMostCars * fRow), 0);
		}
	}

	virtual void MakeFocus(bool focus)
	{
		BView::MakeFocus(focus);
		Invalidate();
	}

	// Left and right to another part of the day, up and down for the cars
	virtual void KeyDown(const char* bytes, int32 count)
	{
		const int cars = std::min(fCars, (int)fPlan[fAt]);
		switch (bytes[0]) {
			case B_LEFT_ARROW:
				fAt = std::max(0, fAt - 1);
				Invalidate();
				break;
			case B_RIGHT_ARROW:
				fAt = std::min(kDayParts - 1, fAt + 1);
				Invalidate();
				break;
			case B_UP_ARROW:
				_Send(fAt, std::min(fCars, cars + 1));
				break;
			case B_DOWN_ARROW:
				_Send(fAt, std::max(1, cars - 1));
				break;
			default:
				BView::KeyDown(bytes, count);
				break;
		}
	}

	virtual void MouseDown(BPoint where)
	{
		SetMouseEventMask(B_POINTER_EVENTS);
		fPressed = true;
		_Set(where);
	}

	virtual void MouseMoved(BPoint where, uint32, const BMessage*)
	{
		if (Window()->CurrentMessage()->GetInt32("buttons",
				B_PRIMARY_MOUSE_BUTTON) == 0) {
			fPressed = false;		// the release got lost
		}
		if (fPressed)
			_Set(where);
	}

	virtual void MouseUp(BPoint)
	{
		fPressed = false;
	}

private:
	enum { kMostCars = 8 };

	void _Set(BPoint where)
	{
		const int part = (int)(where.x / (panel_width() + 1) * kDayParts);
		if (part < 0 || part >= kDayParts)
			return;
		const int cars = std::max(1, std::min(fCars,
			kMostCars - (int)floorf(where.y / fRow)));
		_Send(part, cars);
	}

	void _Send(int part, int cars)
	{
		BMessage message(kMsgPlan);
		message.AddInt32("part", part);
		// All of them: also those that come later
		message.AddInt32("cars", cars == fCars ? kMostCars : cars);
		BMessenger(Parent()).SendMessage(&message);
	}

	uint8_t	fPlan[kDayParts];
	int		fCars;
	int		fNow;
	float	fRow;
	int		fAt;		// of the keyboard
	bool	fPressed;
};


// #pragma mark - FirstView


// Which way empty cars look first in each part of the day: an arrow below
// each column of the plan. A click goes to the next one.
class FirstView : public BView {
public:
	FirstView()
		:
		BView("first", B_WILL_DRAW | B_NAVIGABLE),
		fWays(),
		fAt(0)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		fHeight = roundf(be_plain_font->Size() * 28 / 12);
		SetExplicitSize(BSize(panel_width(), fHeight - 1));
		SetToolTip(B_TRANSLATE("Click to change"));
	}

	void Set(const int8_t ways[kDayParts])
	{
		if (memcmp(ways, fWays, sizeof(fWays)) == 0)
			return;
		memcpy(fWays, ways, sizeof(fWays));
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		const float unit = be_plain_font->Size() / 12;
		const float corner = BAppearanceKit::theme_corner_radius(
			BAppearanceKit::B_THEME_CORNER_CONTROL);
		const rgb_color accent = panel_accent_color();
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		for (int part = 0; part < kDayParts; part++) {
			const BRect frame = _Frame(part);
			const int way = fWays[part];
			rgb_color line = way != 0 ? accent
				: panel_text_color();
			line.alpha = way != 0 ? 255 : 90;
			SetHighColor(line);
			r5_fill_round_rect(this, frame, corner, corner);
			if (way == 0) {
				SetHighColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
				const float inside = std::max(0.0f, corner - 1);
				r5_fill_round_rect(this, frame.InsetByCopy(1, 1), inside,
					inside);
			}
			SetHighColor(way != 0 ? r5_label_color_on(accent)
				: ui_color(B_DOCUMENT_TEXT_COLOR));
			SetPenSize(1.6f * unit);
			SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
			const float x = (frame.left + frame.right) / 2;
			const float middle = (frame.top + frame.bottom) / 2;
			const float high = roundf(5.5f * unit);
			const float side = 3.2f * unit;
			StrokeLine(BPoint(x, middle - high), BPoint(x, middle + high));
			if (way >= 0) {
				const BPoint tip(x, middle - high);
				StrokeLine(tip, tip + BPoint(-side, side));
				StrokeLine(tip, tip + BPoint(side, side));
			}
			if (way <= 0) {
				const BPoint tip(x, middle + high);
				StrokeLine(tip, tip + BPoint(-side, -side));
				StrokeLine(tip, tip + BPoint(side, -side));
			}
			SetPenSize(1);
			if (IsFocus() && part == fAt)
				draw_ring(this, frame, corner);
		}
	}

	virtual void MakeFocus(bool focus)
	{
		BView::MakeFocus(focus);
		Invalidate();
	}

	virtual void KeyDown(const char* bytes, int32 count)
	{
		if (bytes[0] == B_LEFT_ARROW || bytes[0] == B_RIGHT_ARROW) {
			fAt = std::max(0, std::min(kDayParts - 1,
				fAt + (bytes[0] == B_LEFT_ARROW ? -1 : 1)));
			Invalidate();
		} else if (bytes[0] == B_SPACE || bytes[0] == B_ENTER)
			_Change(fAt);
		else
			BView::KeyDown(bytes, count);
	}

	virtual void MouseDown(BPoint where)
	{
		for (int part = 0; part < kDayParts; part++) {
			if (_Frame(part).Contains(where))
				_Change(part);
		}
	}

private:
	BRect _Frame(int part) const
	{
		// As the columns of the plan above it
		const float wide = (panel_width() + 1) / kDayParts;
		return BRect(roundf(part * wide), 0, roundf((part + 1) * wide) - 4,
			fHeight - 1);
	}

	void _Change(int part)
	{
		// Both, up, down, and both again
		BMessage message(kMsgFirst);
		message.AddInt32("part", part);
		message.AddInt32("way", fWays[part] == 0 ? 1 : fWays[part] > 0 ? -1
			: 0);
		BMessenger(Parent()).SendMessage(&message);
	}

	int8_t	fWays[kDayParts];
	float	fHeight;
	int		fAt;		// of the keyboard
};


// #pragma mark - InfoPanel


InfoPanel::InfoPanel(TowerView* tower)
	:
	BGroupView(B_VERTICAL, 8),
	fTower(tower),
	fBarRoom(0),
	fWhat(kNothing),
	fId(-1),
	fMark(0),
	fLiftMark(0),
	fFocus(-1),
	fCounted(0),
	fBar(NULL),
	fPicture(NULL),
	fSharp(false),
	fPictureMark(-1),
	fRemodel(NULL),
	fAll(NULL),
	fWork(kStyleWork),
	fNewLook(-1),
	fEverywhere(false),
	fStart(NULL),
	fOpen(NULL),
	fRent(NULL),
	fMove(NULL),
	fPlay(NULL),
	fProgram(NULL),
	fCustomers(NULL),
	fDays(NULL),
	fFollow(NULL),
	fFollowing(NULL),
	fName(NULL),
	fShowsName(false),
	fTyping(false),
	fPlan(NULL),
	fFirst(NULL),
	fLonger(NULL),
	fSecond(NULL),
	fNote(NULL),
	fFloors(NULL),
	fAllReviews(false),
	fCharacters(NULL),
	fCharacter(0),
	fChoose(NULL),
	fSearch(NULL),
	fList(NULL),
	fChosen(-1),
	fChosenGuest(-1),
	fShow(NULL),
	fFollowButton(NULL),
	fMore(NULL),
	fTask(-1),
	fSwap(NULL)
{
	_SetSizes();
}


void
InfoPanel::_SetSizes()
{
	const float wide = panel_width() + fBarRoom;
	SetExplicitMinSize(BSize(wide, B_SIZE_UNSET));
	SetExplicitMaxSize(BSize(wide, B_SIZE_UNSET));
	GroupLayout()->SetInsets(0, 0, fBarRoom, 0);
}


// Free at the right, for a scroll bar that floats over the page
void
InfoPanel::SetBarRoom(float room)
{
	if (room == fBarRoom)
		return;
	fBarRoom = room;
	_SetSizes();
}


void
InfoPanel::ShowAgain()
{
	switch (fWhat) {
		case kTower:
			ShowTower();
			break;
		case kRoom:
			ShowRoom(fId);
			break;
		case kLiftShaft:
			ShowLift(fId);
			break;
		case kPerson:
			ShowPerson(fId);
			break;
		case kKnown:
			ShowKnown(fId);
			break;
		case kPeoplePage:
			ShowPeople();
			break;
		case kTasksPage:
			ShowTasks();
			break;
		case kPetPage:
			ShowPet(fId);
			break;
		case kRemodelPage:
			ShowRemodel(fId);
			break;
		default:
			break;
	}
}


void
InfoPanel::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	ShowTower();
}


void
InfoPanel::_Begin(What what, int id)
{
	fFocus = -1;
	fTyping = fName != NULL && fName->TextView()->IsFocus();
	if (fTyping) {
		// Without the message it would send now: the page it is for is gone
		// by the time that comes.
		fName->SetMessage(NULL);
		fTyped = fName->Text();
		fName->TextView()->GetSelection(&fSelected[0], &fSelected[1]);
		if (what != fWhat || id != fId) {
			_SetName(fTyped);
			fTyping = false;
		}
	}
	if (what != fWhat || id != fId) {
		fAllReviews = false;
		fCharacter = 0;
		fTask = -1;
		fNewLook = -1;
		fEverywhere = false;
		// Another page begins at the top.
		ScrollTo(B_ORIGIN);
	} else if (Window()->CurrentFocus() != NULL) {
		// The keyboard stays where it was on the page.
		std::vector<BView*> before;
		find_navigable(this, before);
		const auto found = std::find(before.begin(), before.end(),
			Window()->CurrentFocus());
		if (found != before.end())
			fFocus = found - before.begin();
	}
	fWhat = what;
	fId = id;
	while (BLayoutItem* const item = GroupLayout()->RemoveItem((int32)0)) {
		BView* const view = item->View();
		if (view != NULL) {
			view->RemoveSelf();
			delete view;
		} else
			delete item;
	}
	fLines.clear();
	fBar = NULL;
	fPicture = NULL;
	fSharp = false;
	fPictureMark = -1;
	fRemodel = NULL;
	fWorks.clear();
	fWorkKinds.clear();
	fStyles.clear();
	fSharpStyles.clear();
	fAll = NULL;
	fStart = NULL;
	fOpen = NULL;
	fRent = NULL;
	fMove = NULL;
	fPlay = NULL;
	fProgram = NULL;
	fCustomers = NULL;
	fDays = NULL;
	fFollow = NULL;
	fFollowing = NULL;
	fName = NULL;
	fPlan = NULL;
	fFirst = NULL;
	fLonger = NULL;
	fSecond = NULL;
	fNote = NULL;
	fRiders.clear();
	fFloors = NULL;
	fCharacters = NULL;
	fChoose = NULL;
	fSearch = NULL;
	fList = NULL;
	fEntries.clear();
	fRows.clear();
	fSharpRows.clear();
	fShow = NULL;
	fFollowButton = NULL;
	fMore = NULL;
	fTasks.clear();
	fSwap = NULL;
}


void
InfoPanel::_End()
{
	GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	dress_views(this);
	if (fTyping && fName != NULL) {
		// Someone came or left while a name was typed.
		fName->TextView()->SetText(fTyped);
		fName->MakeFocus();
		fName->TextView()->Select(fSelected[0], fSelected[1]);
		fShowsName = true;
	} else if (fFocus >= 0) {
		std::vector<BView*> now;
		find_navigable(this, now);
		if (!now.empty())
			now[std::min(fFocus, (int)now.size() - 1)]->MakeFocus();
	}
	Window()->PostMessage(kMsgPanelSized);
}


void
InfoPanel::_SetTitle(const char* title)
{
	if (strcmp(Window()->Title(), title) != 0)
		Window()->SetTitle(title);
}


void
InfoPanel::SetTowerName(const BString& name)
{
	fTowerName = name;
	if (fWhat == kTower)
		_SetTitle(fTowerName);
}


void
InfoPanel::_AddTitle(const char* title)
{
	if (GroupLayout()->CountItems() > 0)
		GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(4));
	GlassLabel* const view = new GlassLabel(title);
	view->SetFont(be_bold_font);
	view->SetTruncation(B_TRUNCATE_END);
	view->SetExplicitSize(BSize(panel_width(), B_SIZE_UNSET));
	GroupLayout()->AddView(view);
}


void
InfoPanel::_AddNote(const char* text)
{
	GroupLayout()->AddView(new GlassLabel(wrapped_text(text), true));
}


void
InfoPanel::_AddLine(int which, const char* label)
{
	BGroupView* const line = new BGroupView(B_HORIZONTAL, 8);
	GlassLabel* const name = new GlassLabel(label, true);
	GlassLabel* const value = new GlassLabel("");
	value->SetAlignment(B_ALIGN_RIGHT);
	value->SetTruncation(B_TRUNCATE_END);
	value->SetExplicitMinSize(BSize(20, B_SIZE_UNSET));
	value->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	line->GroupLayout()->AddView(name, 0);
	line->GroupLayout()->AddView(value, 1);
	line->SetExplicitSize(BSize(panel_width(), B_SIZE_UNSET));
	GroupLayout()->AddView(line);
	fLines.push_back({ value, which });
}


// The first one, without a number, has the names of the two.
void
InfoPanel::_AddMoneyLine(int which, const char* label)
{
	const BString names[] = { B_TRANSLATE("This season"),
		B_TRANSLATE("Last season") };
	const float wide = ceilf(std::max(be_plain_font->StringWidth(
			money_text(-88888888)), std::max(
				be_plain_font->StringWidth(names[0]),
				be_plain_font->StringWidth(names[1]))));
	BGroupView* const line = new BGroupView(B_HORIZONTAL, 6);
	GlassLabel* const name = new GlassLabel(label, which >= 0);
	if (which < 0)
		name->SetFont(be_bold_font);
	name->SetTruncation(B_TRUNCATE_END);
	name->SetExplicitMinSize(BSize(20, B_SIZE_UNSET));
	name->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	line->GroupLayout()->AddView(name, 1);
	for (int i = 0; i < 2; i++) {
		GlassLabel* const value = new GlassLabel(which < 0
			? names[i].String() : "", which < 0 || i == 1);
		value->SetAlignment(B_ALIGN_RIGHT);
		value->SetExplicitSize(BSize(wide, B_SIZE_UNSET));
		line->GroupLayout()->AddView(value, 0);
		if (which >= 0)
			fLines.push_back({ value, which + i * kLineLast });
	}
	line->SetExplicitSize(BSize(panel_width(), B_SIZE_UNSET));
	GroupLayout()->AddView(line);
}


void
InfoPanel::_SetLine(int which, const char* text)
{
	for (const Line& line : fLines) {
		if (line.which == which && strcmp(line.value->Text(), text) != 0)
			line.value->SetText(text);
	}
}


BarView*
InfoPanel::_AddBar()
{
	BarView* const bar = new BarView();
	GroupLayout()->AddView(bar);
	return bar;
}


void
InfoPanel::_SetBar(BarView* bar, float value, bool mood)
{
	if (bar != NULL) {
		bar->Set(value, !mood ? panel_accent_color()
			: value < kPoorMood ? bad_color()
			: value < kGoodMood ? make_color(226, 160, 36)
			: good_color());
	}
}


void
InfoPanel::_SetLoad(float load)
{
	if (fBar != NULL) {
		fBar->Set(load, load > 1 ? bad_color()
			: load > 0.8f ? make_color(226, 160, 36)
			: good_color());
	}
}


BButton*
InfoPanel::_AddButton(const char* label, uint32 what, bool accent)
{
	BButton* const button = _MakeButton(label, what, accent);
	GroupLayout()->AddView(button);
	return button;
}


BGroupView*
InfoPanel::_MakePair(BButton* first, BButton* second)
{
	BGroupView* const row = new BGroupView(B_HORIZONTAL, 8);
	const float wide = floorf((panel_width() - 8) / 2) - 1;
	for (BButton* const button : { first, second }) {
		button->SetExplicitMinSize(BSize(wide,
			button->ExplicitMinSize().height));
		button->SetExplicitMaxSize(BSize(wide,
			button->ExplicitMaxSize().height));
		row->GroupLayout()->AddView(button);
	}
	return row;
}


BButton*
InfoPanel::_MakeButton(const char* label, uint32 what, bool accent)
{
	BButton* const button = accent
		? new BAccentButton("button", label, new BMessage(what))
		: new BButton("button", label, new BMessage(what));
	button->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	button->SetTarget(this);
	return button;
}


void
InfoPanel::_AddPicture()
{
	fPicture = new BitmapView(panel_width() + 1, kPicture);
	GroupLayout()->AddView(fPicture);
	_ShowPicture();
}


// Again when a large picture has been read, until it is this one
void
InfoPanel::_ShowPicture()
{
	Shelf* const shelf = fTower->Pictures();
	if (fPicture == NULL || shelf == NULL || fSharp)
		return;
	const int changes = shelf->Changes();
	if (changes == fPictureMark)
		return;
	float scale = 1;
	if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
		scale = 1;
	const int width = (int)floorf((panel_width() + 1) * scale);
	const int height = (int)floorf(kPicture * scale);
	const World& world = fTower->TheWorld();
	BBitmap* bitmap = NULL;
	if (fWhat == kRoom) {
		const Room* const room = world.FindRoom(fId);
		if (room == NULL)
			return;
		const bool paints = !room->IsReady() && !room->IsNew();
		bitmap = room_bitmap(*shelf, room->kind,
			paints ? room->toLook : room->look,
			paints ? room->toFine : room->fine,
			world.TheSeason(), width, height, &fSharp);
	} else if (fWhat == kLiftShaft) {
		const Lift* const lift = world.FindLift(fId);
		if (lift != NULL)
			bitmap = lift_bitmap(*shelf, lift->kind, width, height,
				&fSharp);
	} else if (fWhat == kPerson) {
		const Person* const person = world.FindPerson(fId);
		if (person != NULL)
			bitmap = person_bitmap(*shelf, person->look, width, height,
				&fSharp);
	} else if (fWhat == kPetPage) {
		const Pet* const pet = world.FindPet(fId);
		if (pet != NULL)
			bitmap = pet_bitmap(*shelf, pet->look, width, height, &fSharp);
	} else if (fWhat == kKnown) {
		bitmap = person_bitmap(*shelf, known_look((KnownGuest)fId), width,
			height, &fSharp);
	}
	if (bitmap != NULL)
		fPicture->SetBitmap(bitmap);
	fPictureMark = changes;
}


void
InfoPanel::_AddPeople(const std::vector<int>& people)
{
	const World& world = fTower->TheWorld();
	LinkGrid* const grid = new LinkGrid();
	for (const int id : people) {
		const Person* const person = world.FindPerson(id);
		if (person == NULL || grid->Count() == kMostPeople)
			continue;
		BMessage* const message = new BMessage(kMsgShow);
		message->AddInt32("person", id);
		PageButton* const button = make_link("person", full_name(*person),
			message, grid->Width());
		button->SetTarget(Window());
		grid->Add(button);
	}
	if (grid->Count() == 0) {
		delete grid;
		return;
	}
	GroupLayout()->AddView(grid);
}


// Who is with the doctor, and who waits
void
InfoPanel::_AddPatients(const Room& room)
{
	const World& world = fTower->TheWorld();
	int count = 0;
	for (const bool waits : { false, true }) {
		for (const int id : room.inside) {
			const Person* const person = world.FindPerson(id);
			if (person == NULL || person->staff || count == kMostPeople
				|| world.WaitsForDoctor(*person) != waits) {
				continue;
			}
			if (count++ == 0)
				_AddTitle(B_TRANSLATE("People"));
			BMessage* const message = new BMessage(kMsgShow);
			message->AddInt32("person", id);
			BGroupView* const line = new BGroupView(B_HORIZONTAL, 8);
			PageButton* const button = make_link("person",
				full_name(*person), message, LinkGrid::Width());
			button->SetTarget(Window());
			line->GroupLayout()->AddView(button, 0);
			line->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
			line->GroupLayout()->AddView(new GlassLabel(waits
				? B_TRANSLATE_COMMENT("Waiting", "for the doctor")
				: B_TRANSLATE("With the doctor"), true), 0);
			line->SetExplicitSize(BSize(panel_width(), B_SIZE_UNSET));
			GroupLayout()->AddView(line);
		}
	}
}


PanelChoice*
InfoPanel::_AddChoice(std::initializer_list<const char*> names, uint32 what,
	int value)
{
	PanelChoice* const choice = new PanelChoice("choice",
		new BMessage(what));
	for (const char* const name : names)
		choice->AddSegment(name);
	choice->SetEqualWidths(true);
	choice->SetAccentChosen(true);
	choice->SetLeast(panel_width());
	choice->SetValue(value);
	choice->SetTarget(this);
	GroupLayout()->AddView(choice);
	return choice;
}


// The player can give another one.
void
InfoPanel::_AddName(const BString& name)
{
	_AddTitle(B_TRANSLATE("Name"));
	fName = new BTextField("name");
	fName->SetText(name);
	fName->SetMessage(new BMessage(kMsgName));
	fName->SetTarget(this);
	fName->TextView()->SetMaxBytes(40);
	GroupLayout()->AddView(fName);
}


// For whom or what this page is
void
InfoPanel::_SetName(const BString& text)
{
	BString name(text);
	name.Trim();
	fTower->LockWorld();
	World& world = fTower->TheWorld();
	Person* const person = fWhat == kPerson ? world.FindPerson(fId) : NULL;
	Room* const room = fWhat == kRoom ? world.FindRoom(fId) : NULL;
	Pet* const pet = fWhat == kPetPage ? world.FindPet(fId) : NULL;
	// The name it has already, or what it is, is no name of its own.
	if (person != NULL && name != full_name(*person))
		person->ownName = name.String();
	else if (pet != NULL && name != pet_name(*pet))
		pet->ownName = name.String();
	else if (room != NULL && can_have_name(room->kind))
		room->ownName = name == room_name(room->kind) ? "" : name.String();
	fTower->UnlockWorld();
}


void
InfoPanel::ShowName()
{
	if (fShowsName && fName != NULL)
		scroll_into_view(fName);
	fShowsName = false;
}


// #pragma mark - the tower


void
InfoPanel::ShowTower()
{
	fTower->LockWorld();
	_Begin(kTower, -1);
	_BuildTower(fTower->TheWorld());
	fMark = _Mark(fTower->TheWorld());
	_RefreshTower(fTower->TheWorld());
	fTower->UnlockWorld();
	_End();
}


static bool
has_hotel(const World& world)
{
	return world.Count(kHotelSingle) + world.Count(kHotelDouble)
		+ world.Count(kHotelSuite) > 0;
}


// What the page of the tower is made of; not the numbers
uint32
InfoPanel::_Mark(const World& world) const
{
	uint32 mark = world.Stars() * 31;
	mark = mark * 31 + world.TheCharacter() * 2 + world.CanChoose();
	for (const int missing : world.Missing())
		mark = mark * 37 + missing + 1;
	for (const Wish& wish : world.Wishes())
		mark = mark * 41 + wish.person + wish.kind * 7;
	mark = mark * 3 + (world.Count(kOffice) > 0);
	mark = mark * 3 + has_hotel(world);
	mark = mark * 3 + (world.Lifts().size() + world.Count(kStairs) > 0);
	return mark * 3 + (world.TopFloor() >= 0);
}


void
InfoPanel::_BuildTower(const World& world)
{
	const int stars = world.Stars();
	_SetTitle(fTowerName);
	if (world.TopFloor() < 0 || world.Population() == 0) {
		_AddTitle(B_TRANSLATE("Getting started"));
		_AddNote(world.TopFloor() < 0
			? B_TRANSLATE("Open Lobby & elevators, pick Lobby and drag along "
				"the street.")
			: world.Count(kOffice) + world.Count(kHomeSmall)
					+ world.Count(kHomeMedium) == 0
				? B_TRANSLATE("Now put an office or a condo above the lobby.")
				: world.Lifts().empty() && world.Count(kStairs) == 0
					? B_TRANSLATE("People need a way up. Build stairs or an "
						"elevator.")
					: B_TRANSLATE("You're open! Let the clock run."));
	}
	_AddLine(kLineStars, stars >= 6 ? B_TRANSLATE("A true Tower")
		: B_TRANSLATE("Stars"));
	fLines.back().value->SetInk(kStarInk);
	_AddLine(kLinePeople, B_TRANSLATE("People"));
	if (world.TopFloor() >= 0)
		_AddLine(kLineHeight, B_TRANSLATE("Height"));
	if (world.TheCharacter() != kNoCharacter)
		_AddLine(kLineCharacter, B_TRANSLATE("Character"));
	if (stars < 6) {
		_AddLine(kLineNext, B_TRANSLATE("People for the next star"));
		fBar = _AddBar();
		for (const int kind : world.Missing()) {
			BString text(B_TRANSLATE("Also needed: %room%"));
			text.ReplaceFirst("%room%", kind == kRoomKinds
				? B_TRANSLATE("an impressed VIP") : room_name((RoomKind)kind));
			_AddNote(text);
		}
	}
	if (world.CanChoose())
		_BuildCharacter(world);
	BButton* const figures = _MakeButton(B_TRANSLATE("Statistics"),
		kMsgStatistics, false);
	BButton* const people = _MakeButton(B_TRANSLATE("People"),
		kMsgPeoplePage, false);
	figures->SetTarget(Window());
	people->SetTarget(Window());
	GroupLayout()->AddView(_MakePair(figures, people));
	_AddButton(B_TRANSLATE("Assignments"), kMsgTasksPage)
		->SetTarget(Window());

	if (!world.Wishes().empty()) {
		_AddTitle(B_TRANSLATE("Wishes"));
		for (const Wish& wish : world.Wishes()) {
			const Person* const person = world.FindPerson(wish.person);
			if (person == NULL)
				continue;
			BString text("%person%: %room%");
			text.ReplaceFirst("%person%", full_name(*person));
			text.ReplaceFirst("%room%", room_name(wish.kind));
			BMessage* const message = new BMessage(kMsgShow);
			message->AddInt32("person", wish.person);
			PageButton* const button = make_link("wish", text, message,
				panel_width());
			button->SetTarget(Window());
			GroupLayout()->AddView(button);
		}
	}

	GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(4));
	_AddMoneyLine(-1, B_TRANSLATE("Money"));
	_AddMoneyLine(kLineHomes, B_TRANSLATE("Condos"));
	_AddMoneyLine(kLineOffices, B_TRANSLATE("Offices"));
	_AddMoneyLine(kLineHotels, B_TRANSLATE("Hotel"));
	_AddMoneyLine(kLineFood, B_TRANSLATE("Food & drinks"));
	_AddMoneyLine(kLineShops, B_TRANSLATE("Shops"));
	_AddMoneyLine(kLineFun, B_TRANSLATE("Entertainment"));
	_AddMoneyLine(kLineBuilding, B_TRANSLATE("Construction"));
	_AddMoneyLine(kLineUpkeep, B_TRANSLATE("Maintenance"));
	_AddMoneyLine(kLineEnergy, B_TRANSLATE("Energy"));
	_AddMoneyLine(kLineOther, B_TRANSLATE("Other"));
	_AddMoneyLine(kLineIncome, B_TRANSLATE("Total"));

	_AddTitle(B_TRANSLATE("Today"));
	_AddLine(kLineGas, B_TRANSLATE("Gas"));
	_AddLine(kLinePower, B_TRANSLATE("Power"));
	_AddLine(kLineSun, B_TRANSLATE("Solar power"));
	_AddLine(kLineWind, B_TRANSLATE("Wind power"));
	_AddLine(kLineWait, B_TRANSLATE("Elevator wait"));
	if (has_hotel(world))
		_AddLine(kLineClean, B_TRANSLATE("Rooms to clean"));
}


void
InfoPanel::_RefreshTower(const World& world)
{
	const int stars = world.Stars();
	if (stars < 6) {
		const int needed = world.PeopleFor(stars + 1);
		BString text(number_text(world.Population()));
		text << " / " << number_text(needed);
		_SetLine(kLineNext, text);
		_SetBar(fBar, std::min(1.0f, world.Population() / (float)needed),
			false);
	}
	_SetLine(kLinePeople, number_text(world.Population()));
	_SetLine(kLineHeight, meters_text((int)roundf(
		(world.TopFloor() + 1) * kFloorMeters)));
	_SetLine(kLineStars, stars_text(std::min(5, stars)));
	_SetLine(kLineCharacter, character_name(world.TheCharacter()));
	for (const int last : { 0, 1 }) {
		const World::Balance& season = last != 0 ? world.LastQuarter()
			: world.ThisQuarter();
		const struct {
			int		line;
			int64_t	money;
		} kValues[] = {
			{ kLineHomes, season.homes }, { kLineOffices, season.offices },
			{ kLineHotels, season.hotels }, { kLineFood, season.food },
			{ kLineShops, season.shops }, { kLineFun, season.fun },
			{ kLineBuilding, season.building },
			{ kLineUpkeep, season.upkeep }, { kLineEnergy, season.energy },
			{ kLineOther, season.other }, { kLineIncome, season.Total() }
		};
		for (const auto& value : kValues) {
			_SetLine(value.line + last * kLineLast,
				money_text(value.money));
		}
	}
	const World::Energy energy = world.EnergyOf(world.TheSeason(),
		world.TheWeather());
	_SetLine(kLineGas, money_text(-energy.gas));
	_SetLine(kLinePower, money_text(-energy.power));
	_SetLine(kLineSun, money_text(energy.sun));
	_SetLine(kLineWind, money_text(energy.wind));
	_SetLine(kLineWait, minutes_text(world.MeanWait()));
	_SetLine(kLineClean, number_text(world.DirtyRooms()));
}


// #pragma mark - a room


void
InfoPanel::ShowRoom(int id)
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Room* const room = world.FindRoom(id);
	if (room != NULL) {
		_Begin(kRoom, id);
		_BuildRoom(world, *room);
		_RefreshRoom(world, *room);
	}
	fTower->UnlockWorld();
	if (room != NULL)
		_End();
}


void
InfoPanel::_BuildRoom(const World& world, const Room& room)
{
	BString title(full_name(room));
	title << " \xC2\xB7 " << floor_text(room.floor);
	_SetTitle(title);
	_AddPicture();
	if (!room.ownName.empty())
		_AddNote(room_name(room.kind));
	const bool pays = is_home(room.kind) || is_hotel(room.kind)
		|| room.kind == kOffice;
	_AddLine(kLineState, pays ? B_TRANSLATE("Status") : B_TRANSLATE("Now"));
	if (!room.IsReady()) {
		// The rest of the page comes when the builders are gone.
		fBar = _AddBar();
		if (World::CanMove(room.kind) && room.IsNew())
			fMove = _AddButton("", kMsgMoveRoom);
		const Plan* const plan = world.PlanFor(room.id);
		if (plan != NULL && !plan->rest.empty())
			_AddButton(B_TRANSLATE("Stop after this floor"), kMsgStopPlan);
		if (can_have_name(room.kind))
			_AddName(full_name(room));
		fCounted = _CountOf(world, room);
		return;
	}
	if (room.IsClosedFind()) {
		_BuildFind(room);
		fCounted = _CountOf(world, room);
		return;
	}
	if (pays) {
		_AddLine(kLineMood, B_TRANSLATE("Satisfaction"));
		fBar = _AddBar();
		_AddLine(kLineClass, B_TRANSLATE("Class"));
	} else if (room.kind == kMedical) {
		_AddLine(kLineToday, B_TRANSLATE("Patients today"));
		_AddLine(kLineLoad, B_TRANSLATE_COMMENT("Inside", "people"));
		fBar = _AddBar();
		_AddLine(kLineWaiting, B_TRANSLATE("Waiting now"));
		_AddNote(B_TRANSLATE("People with stress calm down here."));
		_AddPatients(room);
	} else if (room_type(room.kind).visitors > 0)
		_BuildVisitors(world, room);
	if (has_reviews(room.kind))
		_BuildReviews(room);
	if (pays || has_price(room.kind)) {
		_AddTitle(!pays ? B_TRANSLATE("Prices")
			: is_home(room.kind) && !room.rented ? B_TRANSLATE("Price")
			: B_TRANSLATE("Rent"));
		// Not a BMenuField: its destructor waits for the open menu, which
		// waits for this window, and this page is made again when someone
		// moves in.
		fRent = new BButton("rent", rent_name(room.rent),
			new BMessage(kMsgRent));
		fRent->SetBehavior(BButton::B_POP_UP_BEHAVIOR);
		fRent->SetPopUpMessage(new BMessage(kMsgRent));
		fRent->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		// Its price was paid.
		fRent->SetEnabled(!is_home(room.kind) || room.rented
			|| room.state != kUsed);
		fRent->SetTarget(this);
		GroupLayout()->AddView(fRent);
	}
	if (room.kind == kHousekeeping)
		_AddLine(kLineClean, B_TRANSLATE("Rooms to clean"));
	if (is_station(room.kind) || room.kind == kStationHall)
		_BuildStation();
	else if (room.kind == kParking || room.kind == kGarage) {
		_AddLine(kLineParked, B_TRANSLATE("Cars parked"));
		fBar = _AddBar();
		_AddLine(kLineToday, B_TRANSLATE("Visitors by car"));
		_AddLine(kLineBusiest, B_TRANSLATE("Busiest hour"));
	} else if (room.kind == kRecycling) {
		_AddLine(kLineLoad, B_TRANSLATE("Trash"));
		fBar = _AddBar();
		if (world.RecyclingLoad() > 0.8f) {
			_AddNote(world.RecyclingLoad() > 1
				? B_TRANSLATE("Too much. Build another one.")
				: B_TRANSLATE("Almost full. Build another one."));
		}
	} else if (World::ServedBy(room.kind) > 0) {
		_AddLine(kLineLoad, room.kind == kArchive ? B_TRANSLATE("Offices")
			: room.kind == kWineCellar ? B_TRANSLATE("Restaurants and pubs")
			: room.kind == kStorage ? B_TRANSLATE("Condos")
			: B_TRANSLATE("Elevators"));
		fBar = _AddBar();
		_AddNote(room_note(room.kind));
	}
	if (pays || room.kind == kArchive)
		_AddLine(kLineEarned, B_TRANSLATE("Earned this season"));
	if (room.kind == kCinema) {
		_AddLine(kLineFilm, B_TRANSLATE("Audience"));
		BString text(B_TRANSLATE("New movie, %money%"));
		text.ReplaceFirst("%money%", money_text(World::FilmCost(false)));
		_AddButton(text, kMsgFilm);
		text = B_TRANSLATE("Blockbuster, %money%");
		text.ReplaceFirst("%money%", money_text(World::FilmCost(true)));
		_AddButton(text, kMsgGrandFilm);
	}
	if (room.state == kVermin) {
		BString text(B_TRANSLATE("Renovate, %money%"));
		text.ReplaceFirst("%money%", money_text(5000));
		_AddButton(text, kMsgRenew);
	}
	if (World::CanRemodel(room.kind)) {
		if (world.PlanFor(room.id) != NULL) {
			_AddNote(B_TRANSLATE("The builders come here later."));
			_AddButton(B_TRANSLATE("Stop after this floor"), kMsgStopPlan);
		} else {
			fRemodel = _AddButton(B_TRANSLATE("Remodel" B_UTF8_ELLIPSIS),
				kMsgRemodel);
		}
	}
	if (World::CanMove(room.kind))
		fMove = _AddButton("", kMsgMoveRoom);
	if (!room.people.empty()) {
		_AddTitle(is_home(room.kind) ? household_name(room.household)
			: B_TRANSLATE("People"));
		_AddPeople(room.people);
	}
	const Pet* const pet = world.PetIn(room.id);
	if (pet != NULL) {
		_AddTitle(pet->look < kDogLooks ? B_TRANSLATE("Dog")
			: B_TRANSLATE("Cat"));
		BMessage* const message = new BMessage(kMsgShow);
		message->AddInt32("person", pet->id);
		LinkGrid* const grid = new LinkGrid();
		PageButton* const button = make_link("pet", pet_name(*pet), message,
			grid->Width());
		button->SetTarget(Window());
		grid->Add(button);
		GroupLayout()->AddView(grid);
	}
	if (can_have_name(room.kind))
		_AddName(full_name(room));
	fCounted = _CountOf(world, room);
}


// Nobody has been here for a long time.
void
InfoPanel::_BuildFind(const Room& room)
{
	_AddNote(B_TRANSLATE("The builders broke through a wall and found "
		"this."));
	BString text(room_note(room.kind));
	_AddNote(text << ".");
	text = B_TRANSLATE("Open to visitors, %money%");
	text.ReplaceFirst("%money%", money_text(World::OpenCost(room.kind)));
	fOpen = _AddButton(text, kMsgOpenFind, true);
	if (room.kind == kVault) {
		text = B_TRANSLATE("Sell the gold, %money%");
		text.ReplaceFirst("%money%", money_text(World::GoldValue()));
		_AddButton(text, kMsgSellGold);
		_AddNote(B_TRANSLATE("Without the gold the vault is an empty "
			"floor."));
	}
}


// What visitors and guests say
void
InfoPanel::_BuildReviews(const Room& room)
{
	_AddTitle(B_TRANSLATE("What guests say"));
	if (room.reviews.empty()) {
		_AddNote(B_TRANSLATE("No reviews yet."));
		return;
	}
	_AddLine(kLineRating, B_TRANSLATE("Rating"));
	fLines.back().value->SetInk(kStarInk);
	size_t shown = 0;
	for (const Review& review : room.reviews) {
		if (shown++ == kFewReviews && !fAllReviews) {
			_AddButton(B_TRANSLATE("More reviews"), kMsgReviews);
			break;
		}
		GroupLayout()->AddView(new ReviewView(review.stars,
			review_text(room.kind, review.reason), review_name(review)));
	}
}


// Of what people visit
void
InfoPanel::_BuildVisitors(const World& world, const Room& room)
{
	const bool earns = room_type(room.kind).income > 0;
	if (World::NeedsCustomers(room.kind)) {
		_AddLine(kLineToday, B_TRANSLATE("Customers today"));
		_AddLine(kLineEarned, B_TRANSLATE("Earned this season"));
		_AddTitle(B_TRANSLATE("Customers per day"));
		fCustomers = new DaysView();
		GroupLayout()->AddView(fCustomers);
		if (world.IsSlow(room)) {
			GlassLabel* const few = new GlassLabel(
				B_TRANSLATE("Too few customers."));
			few->SetInk(kBadInk);
			GroupLayout()->AddView(few);
		}
		return;
	}
	if (room.kind == kTheater)
		_AddLine(kLineYesterday, B_TRANSLATE("Visitors yesterday"));
	else {
		_AddLine(kLineToday, B_TRANSLATE("Visitors today"));
		_AddLine(kLineYesterday, B_TRANSLATE("Yesterday"));
	}
	if (earns)
		_AddLine(kLineEarned, B_TRANSLATE("Earned this season"));
	if (room.kind == kTheater) {
		_AddTitle(B_TRANSLATE("Program"));
		fProgram = _AddChoice({ B_TRANSLATE_COMMENT("Play", "in a theater"),
			B_TRANSLATE("Concert") }, kMsgProgram, room.look);
		_AddLine(kLineFilm, B_TRANSLATE("Audience"));
		fPlay = _AddButton(" ", kMsgPlay, true);
	}
}


// The page is made again when this is another number.
int
InfoPanel::_CountOf(const World& world, const Room& room)
{
	int count = (room.people.size() * 8 + room.state) * 4 + room.fine * 2
		+ world.IsSlow(room);
	const Pet* const pet = world.PetIn(room.id);
	count = (count * 31 + (pet != NULL ? pet->id : 0)) % 1000003 * 4
		+ (room.look > 0) * 2 + (world.PlanFor(room.id) != NULL);
	if (has_reviews(room.kind))
		count = (count * 31 + room.rated) % 1000003;
	if (is_station(room.kind) || room.kind == kStationHall)
		count = world.Count(kPlatform) * 2 + world.Count(kTrack);
	else if (room.kind == kRecycling) {
		const float load = world.RecyclingLoad();
		count = load > 1 ? 2 : load > 0.8f ? 1 : 0;
	} else if (room.kind == kMedical) {
		for (const int id : room.inside) {
			const Person* const person = world.FindPerson(id);
			if (person != NULL && !person->staff) {
				count = (count * 31 + id * 2
					+ world.WaitsForDoctor(*person)) % 1000003;
			}
		}
	}
	return count * 2 + room.IsReady();
}


// The same for each part of it
void
InfoPanel::_BuildStation()
{
	const World& world = fTower->TheWorld();
	_AddLine(kLineToday, B_TRANSLATE("Travelers today"));
	_AddLine(kLineBusiest, B_TRANSLATE("Busiest hour"));
	_AddTitle(B_TRANSLATE("Station"));
	_AddLine(kLinePlatform, B_TRANSLATE("Platform"));
	_AddLine(kLineTracks, B_TRANSLATE("Tracks"));
	if (world.Count(kPlatform) == 0)
		fLonger = _AddButton("", kMsgLonger, true);
	if (world.Count(kTrack) == 0)
		fSecond = _AddButton("", kMsgTrack, fLonger == NULL);
	if (fLonger != NULL || fSecond != NULL) {
		fNote = new GlassLabel("", true);
		GroupLayout()->AddView(fNote);
	}
}


void
InfoPanel::_RefreshStation()
{
	World& world = fTower->TheWorld();
	_SetLine(kLinePlatform, meters_text(room_type(kMetro).cells
		* (world.Count(kPlatform) > 0 ? 2 : 1)));
	_SetLine(kLineTracks, number_text(1 + world.Count(kTrack)));
	BString why;
	for (const bool track : { false, true }) {
		BButton* const button = track ? fSecond : fLonger;
		if (button == NULL)
			continue;
		int64_t cost = 0;
		const BuildResult result = world.ExtendStation(track, true, &cost);
		BString text = track ? B_TRANSLATE("Second track") : B_TRANSLATE("Longer "
			"platform");
		if (cost > 0) {
			// The same mark between the two in every language
			text << ", " << money_text(cost);
		}
		if (text != button->Label())
			button->SetLabel(text);
		if (button->IsEnabled() != (result == kBuilt))
			button->SetEnabled(result == kBuilt);
		if (result != kBuilt && why.IsEmpty()) {
			why = result == kNoMoney ? result_text(result)
				: track ? B_TRANSLATE("No room for a second track.")
				: B_TRANSLATE("No room for a longer platform.");
		}
	}
	if (fNote != NULL) {
		why = wrapped_text(why);
		if (why != fNote->Text())
			fNote->SetText(why);
	}
}


// Who came by metro or by car
void
InfoPanel::_RefreshFlow(const World& world, const Room& room)
{
	const bool cars = room.kind == kParking || room.kind == kGarage;
	const Flow& flow = cars ? world.ByCar() : world.ByMetro();
	_SetLine(kLineToday, number_text(flow.today));
	_SetLine(kLineBusiest, flow.yesterday > 0
		? time_text(flow.busiest * 60) : BString("\xE2\x80\x93"));
	if (cars) {
		const int taken = world.TakenSpaces().size();
		const int spaces = std::max(1, world.Spaces());
		BString text(number_text(taken));
		text << " / " << number_text(spaces);
		_SetLine(kLineParked, text);
		_SetLoad(taken / (float)spaces);
	}
}


void
InfoPanel::_RefreshRoom(const World& world, const Room& room)
{
	BString state;
	if (room.fire > 0)
		state = B_TRANSLATE("On fire!");
	else if (!room.IsReady()) {
		state = B_TRANSLATE("Ready at %time%");
		state.ReplaceFirst("%time%", time_text(World::MinuteOf(room.ready)));
	} else if (room.id >= 0 && !fTower->TheWorld().IsReached(room))
		state = B_TRANSLATE("No way to walk here");
	else if (room.IsClosedFind())
		state = B_TRANSLATE_COMMENT("Not open yet", "what was found");
	else if (room.state == kVermin)
		state = B_TRANSLATE("Pests");
	else if (room.state == kDirty)
		state = B_TRANSLATE("Needs cleaning");
	else if (is_home(room.kind) || room.kind == kOffice
		|| is_hotel(room.kind)) {
		state = room.state == kEmpty
			? room.rented ? B_TRANSLATE("For rent")
				: is_home(room.kind) ? B_TRANSLATE("For sale")
				: B_TRANSLATE("Vacant")
			: is_home(room.kind) && !room.rented
					? household_name(room.household)
				: is_hotel(room.kind) ? B_TRANSLATE("Guests")
				: B_TRANSLATE("Rented");
	} else if (room.kind == kSolar || room.kind == kHelipad
		|| room.kind == kParking || room.kind == kRamp
		|| room.kind == kStairs || room.kind == kEscalator
		|| room.kind == kGallery || room.kind == kPassage
		|| room.kind == kTurbine || room.kind == kLobbyArt
		|| World::ServedBy(room.kind) > 0) {
		state = B_TRANSLATE("In use");
	} else {
		const int opens = is_venue(room.kind) ? world.OpensAt(room) : -1;
		state = world.IsOpen(room) ? B_TRANSLATE("Open")
			: opens >= 0 ? B_TRANSLATE("Opens at %time%")
			: B_TRANSLATE("Closed");
		state.ReplaceFirst("%time%", time_text(opens));
	}
	_SetLine(kLineState, state);
	if (!room.IsReady()) {
		_SetBar(fBar, world.Progress(room), false);
		_RefreshButtons(world, room);
		return;
	}
	if (fOpen != NULL) {
		const bool can = world.CanPay(World::OpenCost(room.kind));
		if (fOpen->IsEnabled() != can)
			fOpen->SetEnabled(can);
	}
	const bool station = is_station(room.kind) || room.kind == kStationHall;
	if (station)
		_RefreshStation();
	if (station || room.kind == kParking || room.kind == kGarage)
		_RefreshFlow(world, room);
	else {
		_SetLine(kLineToday, number_text(room.today));
		BString yesterday(number_text(room.yesterday));
		if (room.kind == kTheater)
			yesterday << " / " << number_text(room_type(room.kind).visitors);
		_SetLine(kLineYesterday, yesterday);
	}
	if (fCustomers != NULL) {
		const int values[DaysView::kDays] = { room.past[3], room.past[2],
			room.past[1], room.past[0], room.yesterday, room.today };
		fCustomers->Set(values, !world.IsOpen(room)
			&& world.OpensAt(room) < 0);
	}
	if (room.kind == kMedical) {
		const int patients = world.Patients(room);
		int waiting = 0;
		for (const int id : room.inside) {
			const Person* const person = world.FindPerson(id);
			waiting += person != NULL && world.WaitsForDoctor(*person);
		}
		BString text(number_text(patients));
		text << " / " << number_text(World::kPatients);
		_SetLine(kLineLoad, text);
		_SetLine(kLineWaiting, number_text(waiting));
		if (fBar != NULL) {
			fBar->Set(patients / (float)World::kPatients,
				good_color());
		}
	}
	if (room.kind == kRecycling) {
		BString text(B_TRANSLATE("%number% / %most% people"));
		text.ReplaceFirst("%number%", number_text(world.Population()));
		text.ReplaceFirst("%most%", number_text(World::kPeopleForRecycling
			* std::max(1, world.CountReady(kRecycling))));
		_SetLine(kLineLoad, text);
		_SetLoad(world.RecyclingLoad());
	} else if (World::ServedBy(room.kind) > 0) {
		const int needed = world.Demand(room.kind);
		const int most = World::ServedBy(room.kind)
			* std::max(1, world.CountReady(room.kind));
		BString text(number_text(needed));
		text << " / " << number_text(most);
		_SetLine(kLineLoad, text);
		_SetLoad(needed / (float)most);
	}
	const bool pays = is_home(room.kind) || is_hotel(room.kind)
		|| room.kind == kOffice;
	if (fBar != NULL && pays) {
		const float mood = world.Quality(room, NULL, NULL);
		_SetBar(fBar, mood, true);
		float noise = 0;
		float access = 0;
		world.Quality(room, &noise, &access);
		_SetLine(kLineMood, mood >= kGoodMood ? B_TRANSLATE("Good")
			: access > noise && access > 0.1f ? B_TRANSLATE("Long waits")
			: noise > 0.1f ? B_TRANSLATE("Too noisy")
			: mood >= kPoorMood ? B_TRANSLATE("Fair")
			: room.rent > 1 ? B_TRANSLATE("Too expensive")
			: B_TRANSLATE("Poor"));
	}
	if (room.kind == kHousekeeping)
		_SetLine(kLineClean, number_text(world.DirtyRooms()));
	_SetLine(kLineEarned, money_text(room.earned));
	if (room.rated > 0) {
		_SetLine(kLineRating, rating_stars(room.rating) << " "
			<< rating_text(room.rating));
	}
	if (room.kind == kCinema || room.kind == kTheater) {
		const float pull = world.FilmPull(room);
		_SetLine(kLineFilm, !fTower->TheWorld().IsReached(room)
				|| room.today + room.yesterday == 0
				? B_TRANSLATE_COMMENT("Nobody yet", "the audience")
			: room.kind == kTheater && world.Day() == room.since
				? B_TRANSLATE_COMMENT("Still new", "a play or concert")
			: pull >= 0.9f ? B_TRANSLATE("Full house")
			: pull >= 0.5f ? B_TRANSLATE("Getting smaller")
			: B_TRANSLATE("Almost empty"));
	}
	if (fRent != NULL) {
		if (strcmp(fRent->Label(), rent_name(room.rent)) != 0)
			fRent->SetLabel(rent_name(room.rent));
		const bool open = !is_home(room.kind) || room.rented
			|| room.state != kUsed;
		if (fRent->IsEnabled() != open)
			fRent->SetEnabled(open);
	}
	_SetLine(kLineClass, room.fine ? B_TRANSLATE("Luxury")
		: B_TRANSLATE("Standard"));
	if (fPlay != NULL && fProgram != NULL) {
		BString text(fProgram->Value() == 1
			? B_TRANSLATE("New concert, %money%")
			: B_TRANSLATE("New play, %money%"));
		text.ReplaceFirst("%money%", money_text(World::PlayCost()));
		if (text != fPlay->Label())
			fPlay->SetLabel(text);
		fPlay->SetEnabled(world.CanPay(World::PlayCost()));
	}
	_RefreshButtons(world, room);
}


// Those that are there from the first day of the builders
void
InfoPanel::_RefreshButtons(const World& world, const Room& room)
{
	if (fMove != NULL) {
		BString text(B_TRANSLATE("Move, %money%"));
		text.ReplaceFirst("%money%",
			money_text(World::MoveCost(room, room.floor)));
		if (text != fMove->Label())
			fMove->SetLabel(text);
		fMove->SetEnabled(world.CanMove(room));
	}
	if (fRemodel != NULL) {
		const bool can = world.CanRemodel(room, kPaintWork);
		if (fRemodel->IsEnabled() != can)
			fRemodel->SetEnabled(can);
	}
}


// #pragma mark - what the builders can do


void
InfoPanel::ShowRemodel(int id)
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Room* const room = world.FindRoom(id);
	const bool can = room != NULL && world.CanRemodel(*room, kPaintWork)
		&& world.PlanFor(id) == NULL;
	if (can) {
		_Begin(kRemodelPage, id);
		_BuildRemodel(world, *room);
		_RefreshRemodel(world, *room);
	}
	fTower->UnlockWorld();
	if (can)
		_End();
	else
		ShowRoom(id);
}


void
InfoPanel::_BuildRemodel(const World& world, const Room& room)
{
	_SetTitle(B_TRANSLATE("Remodel"));
	BString where(full_name(room));
	where << " \xC2\xB7 " << floor_text(room.floor);
	_AddNote(where);
	const int usual = looks_of(room.kind, false);
	if (fNewLook < 0) {
		// The next one, so that there is something to start with
		fWork = room.fine ? kLuxuryWork : usual > 1 ? kStyleWork : kPaintWork;
		fNewLook = (room.look + 1) % looks_of(room.kind, room.fine);
	}
	const bool fine = fWork == kLuxuryWork
		|| (fWork == kPaintWork && room.fine);
	const int looks = looks_of(room.kind, fine);
	if (looks > 1) {
		BGridView* const grid = new BGridView(StyleTile::Gap(),
			StyleTile::Gap());
		for (int look = 0; look < looks; look++) {
			BMessage* const message = new BMessage(kMsgStyle);
			message->AddInt32("look", look);
			StyleTile* const tile = new StyleTile(look, message);
			tile->SetTarget(this);
			BString text(B_TRANSLATE("Style %number%"));
			text.ReplaceFirst("%number%", number_text(look + 1));
			tile->SetToolTip(text);
			grid->GridLayout()->AddView(tile, look % 3, look / 3);
			fStyles.push_back(tile);
		}
		grid->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_TOP));
		fSharpStyles.assign(looks, false);
		GroupLayout()->AddView(grid);
	}
	for (const WorkKind work : { kPaintWork, kStyleWork, kLuxuryWork }) {
		if ((work == kStyleWork && usual < 2)
			|| (work == kLuxuryWork && !can_be_fine(room.kind))) {
			continue;
		}
		static CountFormat hours(B_TRANSLATE("{0, plural, one{# hour} "
			"other{# hours}}"));
		BString note;
		if (work == kLuxuryWork && !world.CanRemodel(room, work)
			&& world.Stars() < 3) {
			note = B_TRANSLATE("Possible from three stars");
		} else {
			hours.Format(note, World::WorkTicks(room.kind, work) * 24
				/ kDayTicks);
			note << " \xC2\xB7 " << money_text(World::WorkCost(room, work));
		}
		BMessage* const message = new BMessage(kMsgWork);
		message->AddInt32("work", work);
		ChoiceRow* const row = new ChoiceRow(work == kPaintWork
				? B_TRANSLATE("Paint only")
			: work == kStyleWork ? B_TRANSLATE("New style")
			: B_TRANSLATE("Luxury"), note, message);
		row->SetTarget(this);
		GroupLayout()->AddView(row);
		fWorks.push_back(row);
		fWorkKinds.push_back(work);
	}
	fAll = new SwitchRow(B_TRANSLATE("All rooms like this one"),
		B_TRANSLATE("One floor at a time"), new BMessage(kMsgEverywhere));
	fAll->SetSizes(panel_width() + 1);
	fAll->SetValue(fEverywhere ? B_CONTROL_ON : B_CONTROL_OFF);
	fAll->SetTarget(this);
	GroupLayout()->AddView(fAll);
	_AddLine(kLineRooms, B_TRANSLATE("Rooms"));
	_AddNote(B_TRANSLATE("The room is closed while the builders are there."));
	fStart = _MakeButton("", kMsgStartWork, true);
	GroupLayout()->AddView(_MakePair(_MakeButton(B_TRANSLATE("Cancel"),
		kMsgLeaveWork, false), fStart));
}


void
InfoPanel::_RefreshRemodel(const World& world, const Room& room)
{
	for (size_t i = 0; i < fWorks.size(); i++) {
		fWorks[i]->SetValue(fWorkKinds[i] == fWork ? B_CONTROL_ON
			: B_CONTROL_OFF);
		const bool can = world.CanRemodel(room, fWorkKinds[i]);
		if (fWorks[i]->IsEnabled() != can)
			fWorks[i]->SetEnabled(can);
	}
	const int look = fWork == kPaintWork ? room.look : fNewLook;
	for (StyleTile* const tile : fStyles)
		tile->SetValue(tile->Look() == look ? B_CONTROL_ON : B_CONTROL_OFF);
	const std::vector<int> rooms = world.RoomsFor(room.id, fWork, look,
		fEverywhere);
	int64_t cost = 0;
	for (const int id : rooms)
		cost += World::WorkCost(*world.FindRoom(id), fWork);
	_SetLine(kLineRooms, number_text(rooms.size()));
	BString text(B_TRANSLATE("Start, %money%"));
	text.ReplaceFirst("%money%", money_text(cost));
	if (text != fStart->Label())
		fStart->SetLabel(text);
	const bool can = !rooms.empty() && world.CanPay(cost);
	if (fStart->IsEnabled() != can)
		fStart->SetEnabled(can);
	_ShowStyles(room);
}


// Again until all the large pictures are there
void
InfoPanel::_ShowStyles(const Room& room)
{
	Shelf* const shelf = fTower->Pictures();
	if (shelf == NULL || shelf->Changes() == fPictureMark)
		return;
	const int changes = shelf->Changes();
	float scale = 1;
	if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
		scale = 1;
	const BSize size = StyleTile::TileSize();
	const bool fine = fWork == kLuxuryWork
		|| (fWork == kPaintWork && room.fine);
	for (size_t i = 0; i < fStyles.size(); i++) {
		if (fSharpStyles[i])
			continue;
		bool sharp = false;
		BBitmap* const bitmap = room_bitmap(*shelf, room.kind, i, fine,
			fTower->TheWorld().TheSeason(),
			(int)floorf((size.width + 1) * scale),
			(int)floorf((size.height + 1) * scale), &sharp);
		if (bitmap != NULL)
			fStyles[i]->SetPicture(bitmap);
		fSharpStyles[i] = sharp;
	}
	fPictureMark = changes;
}


// #pragma mark - a lift


void
InfoPanel::ShowLift(int id)
{
	fTower->LockWorld();
	const Lift* const lift = fTower->TheWorld().FindLift(id);
	if (lift != NULL) {
		_Begin(kLiftShaft, id);
		_BuildLift(*lift);
		_RefreshLift(*lift);
	}
	fTower->UnlockWorld();
	if (lift != NULL)
		_End();
}


void
InfoPanel::_BuildLift(const Lift& lift)
{
	_SetTitle(lift_name(lift.kind));
	fLiftMark = _Mark(lift);
	if (lift.broken > 0) {
		_AddLine(kLineState, B_TRANSLATE("Now"));
		_AddLine(kLineMechanic, B_TRANSLATE("Mechanic"));
		_AddLine(kLineRuns, B_TRANSLATE("Runs again at"));
		fBar = _AddBar();
		_AddLine(kLineWaiting, B_TRANSLATE("Waiting now"));
		BString text(B_TRANSLATE("Repair now, %money%"));
		text.ReplaceFirst("%money%", money_text(World::RepairCost()));
		_AddButton(text, kMsgRepair, true);
		_AddButton(B_TRANSLATE("Wait"), kMsgCloseInfo)->SetTarget(Window());
		_BuildCondition(lift);
		return;
	}
	_AddPicture();
	BGroupView* const row = new BGroupView(B_HORIZONTAL, 4);
	GlassLabel* const label = new GlassLabel(B_TRANSLATE("Cars"));
	GlassLabel* const value = new GlassLabel("");
	value->SetFont(be_bold_font);
	value->SetAlignment(B_ALIGN_CENTER);
	value->SetExplicitSize(BSize(be_plain_font->Size() * 2, B_SIZE_UNSET));
	BButton* const fewer = new BButton("fewer", "\xE2\x88\x92",
		new BMessage(kMsgFewerCars));
	BButton* const more = new BButton("more", "+",
		new BMessage(kMsgMoreCars));
	const float side = roundf(be_plain_font->Size() * 3);
	fewer->SetExplicitSize(BSize(side, B_SIZE_UNSET));
	more->SetExplicitSize(BSize(side, B_SIZE_UNSET));
	BString text(B_TRANSLATE("Add a car, %money%"));
	text.ReplaceFirst("%money%", money_text(lift_type(lift.kind).carCost));
	more->SetToolTip(text);
	fewer->SetEnabled(lift.cars.size() > 1);
	more->SetEnabled(lift.cars.size() < 8);
	fewer->SetTarget(this);
	more->SetTarget(this);
	row->GroupLayout()->AddView(label);
	row->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	row->GroupLayout()->AddView(fewer);
	row->GroupLayout()->AddView(value);
	row->GroupLayout()->AddView(more);
	GroupLayout()->AddView(row);
	fLines.push_back({ value, kLineCars });
	_AddLine(kLineCarried, B_TRANSLATE("People today"));
	_AddLine(kLineWaited, B_TRANSLATE("Average wait"));
	_AddLine(kLineWaiting, B_TRANSLATE("Waiting now"));

	_AddTitle(B_TRANSLATE("In the cars"));
	LinkGrid* const cars = new LinkGrid();
	for (size_t i = 0; i < lift.cars.size(); i++) {
		BMessage* const message = new BMessage(kMsgRiders);
		message->AddInt32("car", i);
		PageButton* const button = make_link("riders", "", message,
			cars->Width());
		button->SetTarget(this);
		button->SetToolTip(B_TRANSLATE("Who is in this car"));
		cars->Add(button);
		fRiders.push_back(button);
	}
	GroupLayout()->AddView(cars);

	_AddTitle(B_TRANSLATE("Cars in service"));
	fDays = new PanelChoice("days", new BMessage(kMsgDays));
	fDays->AddSegment(B_TRANSLATE("Workdays"));
	fDays->AddSegment(B_TRANSLATE("Weekend"));
	fDays->SetEqualWidths(true);
	fDays->SetLeast(panel_width());
	fDays->SetValue(fTower->TheWorld().IsWeekend() ? 1 : 0);
	fDays->SetTarget(this);
	GroupLayout()->AddView(fDays);
	fPlan = new PlanView();
	GroupLayout()->AddView(fPlan);
	_AddTitle(B_TRANSLATE("First to"));
	fFirst = new FirstView();
	GroupLayout()->AddView(fFirst);

	_AddTitle(B_TRANSLATE("Idle cars wait on"));
	LinkGrid* const grid = new LinkGrid();
	for (size_t i = 0; i < lift.cars.size(); i++) {
		BMessage* const message = new BMessage(kMsgCarHome);
		message->AddInt32("car", i);
		BString text(floor_text(lift.cars[i].home));
		PageButton* const button = make_link("home", text, message,
			grid->Width());
		button->SetTarget(this);
		grid->Add(button);
	}
	GroupLayout()->AddView(grid);

	_AddTitle(B_TRANSLATE("Stops"));
	fFloors = new FloorGrid(lift);
	GroupLayout()->AddView(fFloors);

	_BuildCondition(lift);
}


void
InfoPanel::_BuildCondition(const Lift& lift)
{
	_AddTitle(B_TRANSLATE("Condition"));
	_AddLine(kLineServed, B_TRANSLATE("Last maintenance"));
	if (fTower->TheWorld().Count(kMachines) == 0) {
		_AddNote(B_TRANSLATE("A machine room prevents breakdowns."));
	}
}


// What the page of a lift is made of
uint32
InfoPanel::_Mark(const Lift& lift)
{
	uint32 mark = lift.cars.size() + lift.top * 16 + lift.bottom * 4096
		+ (lift.broken > 0 ? 1 << 24 : 0);
	for (const auto& car : lift.cars)
		mark = mark * 31 + car.home;
	return mark;
}


void
InfoPanel::_RefreshLift(const Lift& lift)
{
	const World& world = fTower->TheWorld();
	const int seasons = (world.Day() - lift.served) / kQuarterDays;
	static CountFormat ago(B_TRANSLATE("{0, plural, =0{This season} "
		"one{# season ago} other{# seasons ago}}"));
	BString served;
	if (ago.Format(served, std::max(0, seasons)) != B_OK)
		served = number_text(seasons);
	_SetLine(kLineServed, served);
	if (lift.broken > 0) {
		_SetLine(kLineState, B_TRANSLATE("Out of order"));
		_SetLine(kLineMechanic, B_TRANSLATE("On the way"));
		_SetLine(kLineRuns, time_text(World::MinuteOf(lift.broken)));
		_SetBar(fBar, 1 - (lift.broken - world.Now())
			/ (float)World::kRepairTicks, false);
	}
	_SetLine(kLineCars, number_text(lift.cars.size()));
	_SetLine(kLineCarried, number_text(lift.carried));
	_SetLine(kLineWaited, minutes_text(lift.carried > 0
		? lift.waited / lift.carried : 0));
	int waiting = 0;
	for (const auto& queue : lift.up)
		waiting += queue.size();
	for (const auto& queue : lift.down)
		waiting += queue.size();
	_SetLine(kLineWaiting, number_text(waiting));
	for (size_t i = 0; i < fRiders.size() && i < lift.cars.size(); i++) {
		BString text;
		text << i + 1 << "  \xC2\xB7  "
			<< people_text(lift.cars[i].riders.size());
		if (text != fRiders[i]->Label())
			fRiders[i]->SetLabel(text);
		if (fRiders[i]->IsEnabled() == lift.cars[i].riders.empty())
			fRiders[i]->SetEnabled(!lift.cars[i].riders.empty());
	}
	if (fPlan != NULL) {
		const int days = fDays->Value();
		fPlan->Set(lift.plan[days], lift.cars.size(),
			days == (world.IsWeekend() ? 1 : 0) ? world.DayPart() : -1);
		if (fFirst != NULL)
			fFirst->Set(lift.first[days]);
	}
	if (fFloors != NULL)
		fFloors->Set(lift);
}


// #pragma mark - someone


void
InfoPanel::ShowPerson(int id)
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	if (world.FindPet(id) != NULL) {
		fTower->UnlockWorld();
		ShowPet(id);
		return;
	}
	const Person* const person = world.FindPerson(id);
	const int known = person != NULL ? person->known : 0;
	if (known > 0) {
		fTower->UnlockWorld();
		ShowKnown(known - 1);
		return;
	}
	if (person != NULL) {
		_Begin(kPerson, id);
		_BuildPerson(world, *person);
		_RefreshPerson(world, *person);
	}
	fTower->UnlockWorld();
	if (person != NULL)
		_End();
}


void
InfoPanel::_BuildPerson(const World& world, const Person& person)
{
	_SetTitle(full_name(person));
	_AddPicture();
	_AddNote(person_text(world, person));
	_AddLine(kLineDoing, B_TRANSLATE("Now"));
	_AddLine(kLineMood, B_TRANSLATE("Satisfaction"));
	fBar = _AddBar();

	// Two in one place, equally high: the blue one while she is followed
	fFollow = _AddButton(B_TRANSLATE("Follow"), kMsgFollow);
	fFollowing = _AddButton(B_TRANSLATE("Follow"), kMsgFollow, true);
	fFollowing->Hide();
	_ShowFollowed(fTower->Followed() == person.id);
	const Room* const room = world.FindRoom(person.room);
	if (room != NULL) {
		BMessage* const message = new BMessage(kMsgShow);
		message->AddInt32("room", room->id);
		BButton* const button = new BButton("room", is_home(room->kind)
			? B_TRANSLATE("Show condo") : room->kind == kOffice
				? B_TRANSLATE("Show office")
				: B_TRANSLATE("Show room"), message);
		button->SetTarget(Window());
		button->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		GroupLayout()->AddView(button);
	}
	if (person.kind != kVisitor && person.kind != kGuest) {
		_AddName(full_name(person));
	}
}


static BString
mood_text(const Person& person, float& calm)
{
	// The word goes with the color that _SetBar() gives this: who has stress is
	// never green.
	calm = std::max(0.0f, std::min(1.0f, person.mood
		* (1 - person.stress)));
	return person.stress > 0.7f ? B_TRANSLATE("Furious")
		: person.stress > 0.35f ? B_TRANSLATE("Stressed")
		: calm >= kGoodMood ? B_TRANSLATE("Happy")
		: calm >= kPoorMood ? B_TRANSLATE("Relaxed")
		: B_TRANSLATE_COMMENT("Unhappy", "a person");
}


void
InfoPanel::_RefreshPerson(const World& world, const Person& person)
{
	_SetLine(kLineDoing, state_text(world, person));
	float calm = 0;
	_SetLine(kLineMood, mood_text(person, calm));
	_SetBar(fBar, calm, true);
	_ShowFollowed(fTower->Followed() == person.id);
}


void
InfoPanel::_ShowFollowed(bool followed)
{
	if (fFollow == NULL || fFollow->IsHidden(fFollow) == followed)
		return;
	BButton* const before = followed ? fFollow : fFollowing;
	BButton* const now = followed ? fFollowing : fFollow;
	const bool focus = before->IsFocus();
	before->Hide();
	now->Show();
	// The keyboard stays at it.
	if (focus)
		now->MakeFocus();
}


// #pragma mark - a dog or a cat


void
InfoPanel::ShowPet(int id)
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Pet* const pet = world.FindPet(id);
	if (pet != NULL) {
		_Begin(kPetPage, id);
		_BuildPet(world, *pet);
		_RefreshPet(world, *pet);
	}
	fTower->UnlockWorld();
	if (pet != NULL)
		_End();
}


void
InfoPanel::_BuildPet(const World& world, const Pet& pet)
{
	_SetTitle(pet_name(pet));
	_AddPicture();
	_AddNote(pet_text(world, pet));
	_AddLine(kLineDoing, B_TRANSLATE("Now"));
	const Person* const owner = world.FindPerson(pet.person);
	if (pet.look < kDogLooks && owner != NULL) {
		_AddLine(kLineWalks, B_TRANSLATE("Walks"));
		_SetLine(kLineWalks, World::HasJob(*owner)
			? B_TRANSLATE("Every evening")
			: B_TRANSLATE("Every morning and evening"));
	}
	_AddLine(kLineMood, B_TRANSLATE("Satisfaction"));
	fBar = _AddBar();
	fFollow = _AddButton(B_TRANSLATE("Follow"), kMsgFollow);
	fFollowing = _AddButton(B_TRANSLATE("Follow"), kMsgFollow, true);
	fFollowing->Hide();
	_ShowFollowed(fTower->Followed() == pet.id);
	for (const bool home : { false, true }) {
		BMessage* const message = new BMessage(kMsgShow);
		message->AddInt32(home ? "room" : "person",
			home ? pet.room : pet.person);
		BButton* const button = new BButton("show", home
			? B_TRANSLATE("Show condo") : B_TRANSLATE("Show owner"),
			message);
		button->SetTarget(Window());
		button->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		GroupLayout()->AddView(button);
	}
	_AddName(pet_name(pet));
}


void
InfoPanel::_RefreshPet(const World& world, const Pet& pet)
{
	_SetLine(kLineDoing, pet_state_text(world, pet));
	// It is as happy as who it lives with.
	const Person* const owner = world.FindPerson(pet.person);
	const float mood = owner != NULL ? owner->mood : 0;
	_SetLine(kLineMood, mood >= kGoodMood ? B_TRANSLATE("Happy")
		: mood >= kPoorMood ? B_TRANSLATE("Relaxed")
		: B_TRANSLATE_COMMENT("Unhappy", "a person"));
	_SetBar(fBar, mood, true);
	_ShowFollowed(fTower->Followed() == pet.id);
}


// #pragma mark - people and assignments


void
InfoPanel::_BuildCharacter(const World& world)
{
	_AddTitle(B_TRANSLATE("Choose a character"));
	fCharacters = new BGroupView(B_VERTICAL, 7);
	for (int i = kLivingTower; i < kCharacters; i++) {
		BMessage* const message = new BMessage(kMsgCharacter);
		message->AddInt32("character", i);
		BChoiceCard* const card = new BChoiceCard("character",
			character_name((Character)i), character_note((Character)i),
			message);
		card->SetShowsMarker(false);
		float high = 0;
		card->GetHeightForWidth(panel_width(), NULL, NULL, &high);
		card->SetExplicitSize(BSize(panel_width(), high));
		card->SetTarget(this);
		fCharacters->GroupLayout()->AddView(card);
		if (i == fCharacter)
			card->SetValue(B_CONTROL_ON);
	}
	GroupLayout()->AddView(fCharacters);
	_AddNote(B_TRANSLATE("You can't change this later."));
	fChoose = _AddButton(character_choice((Character)fCharacter),
		kMsgChooseCharacter, true);
	fChoose->SetEnabled(fCharacter != 0);
}


void
InfoPanel::ShowKnown(int guest)
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	_Begin(kKnown, guest);
	_BuildKnown(world, (KnownGuest)guest);
	_RefreshKnown(world);
	fTower->UnlockWorld();
	_End();
}


void
InfoPanel::_BuildKnown(const World& world, KnownGuest guest)
{
	const Story& story = world.StoryOf(guest);
	fMark = story.step;
	_SetTitle(known_name(guest));
	_AddPicture();
	_AddNote(known_work(guest));
	_AddLine(kLineDoing, B_TRANSLATE("Now"));
	for (int step = 0; step < 3; step++) {
		GroupLayout()->AddView(new StepView(story_name(guest, step),
			story_text(guest, step, story.step), step < story.step ? 1
				: step == story.step ? 0 : -1));
	}
	_AddLine(kLineMood, B_TRANSLATE("Satisfaction"));
	fBar = _AddBar();
	fShow = _MakeButton(B_TRANSLATE_COMMENT("Show", "someone"),
		kMsgShowChosen, false);
	fFollowButton = _MakeButton(B_TRANSLATE("Follow"), kMsgFollowChosen,
		true);
	GroupLayout()->AddView(_MakePair(fShow, fFollowButton));
}


void
InfoPanel::_RefreshKnown(const World& world)
{
	fChosen = world.FindKnown((KnownGuest)fId);
	fChosenGuest = fId;
	const Person* const person = world.FindPerson(fChosen);
	float calm = 0;
	if (person != NULL) {
		_SetLine(kLineDoing, state_text(world, *person));
		_SetLine(kLineMood, mood_text(*person, calm));
	} else {
		_SetLine(kLineDoing, B_TRANSLATE("Not in the tower"));
		_SetLine(kLineMood, "\xE2\x80\x93");
	}
	_SetBar(fBar, calm, true);
	for (BButton* const button : { fShow, fFollowButton }) {
		if (button->IsEnabled() != (person != NULL))
			button->SetEnabled(person != NULL);
	}
}


void
InfoPanel::ShowPeople()
{
	const BString before(fSearch != NULL ? fSearch->Text() : "");
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	_Begin(kPeoplePage, -1);
	_BuildPeople();
	fSearch->SetText(before);
	_RefreshPeople(world, true);
	fTower->UnlockWorld();
	_End();
}


void
InfoPanel::_BuildPeople()
{
	_SetTitle(B_TRANSLATE("People"));
	fSearch = new BTextField("search");
	fSearch->SetPlaceholder(B_TRANSLATE("Search for a name"));
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	fSearch->SetMessage(new BMessage(kMsgSearched));
	fSearch->SetTarget(this);
	fSearch->TextView()->SetMaxBytes(40);
	GroupLayout()->AddView(fSearch);
	// Above the list: that can be longer than the panel.
	fShow = _MakeButton(B_TRANSLATE_COMMENT("Show", "someone"),
		kMsgShowChosen, false);
	fFollowButton = _MakeButton(B_TRANSLATE("Follow"), kMsgFollowChosen,
		true);
	GroupLayout()->AddView(_MakePair(fShow, fFollowButton));
	fList = new BGroupView(B_VERTICAL, 2);
	GroupLayout()->AddView(fList);
}


void
InfoPanel::_RefreshPeople(const World& world, bool always)
{
	enum { kGuests, kOwnNames, kWishes, kFound };
	BString wanted(fSearch->Text());
	wanted.Trim();
	std::vector<Entry> entries;
	size_t more = 0;
	const auto add = [&](int group, const Person& person,
			const BString& note) {
		entries.push_back({ group, person.id, person.known - 1, person.look,
			full_name(person), note });
	};
	if (wanted.IsEmpty()) {
		for (int i = 0; i < kKnownGuests; i++) {
			const KnownGuest guest = (KnownGuest)i;
			if (world.StoryOf(guest).step < 0)
				continue;
			const Person* const person = world.FindPerson(
				world.FindKnown(guest));
			BString note(known_work(guest));
			note << " \xC2\xB7 " << (person != NULL
				? state_text(world, *person)
				: BString(B_TRANSLATE("Not in the tower")));
			entries.push_back({ kGuests, person != NULL ? person->id : -1, i,
				known_look(guest), known_name(guest), note });
		}
		for (const auto& pair : world.People()) {
			if (pair.second.ownName.empty())
				continue;
			if (entries.size() < 2 * kMostFound) {
				add(kOwnNames, pair.second,
					person_text(world, pair.second));
			}
		}
		for (const Wish& wish : world.Wishes()) {
			const Person* const person = world.FindPerson(wish.person);
			if (person != NULL)
				add(kWishes, *person, room_name(wish.kind));
		}
	} else {
		for (const auto& pair : world.People()) {
			if (full_name(pair.second).IFindFirst(wanted) < 0)
				continue;
			if (entries.size() < kMostFound) {
				add(kFound, pair.second, person_text(world, pair.second));
			} else
				more++;
		}
	}

	bool same = !always && entries.size() == fEntries.size();
	for (size_t i = 0; same && i < entries.size(); i++) {
		same = entries[i].group == fEntries[i].group
			&& entries[i].person == fEntries[i].person
			&& entries[i].known == fEntries[i].known
			&& entries[i].name == fEntries[i].name;
	}
	if (same) {
		for (size_t i = 0; i < entries.size(); i++)
			fRows[i]->SetNote(entries[i].note);
		fEntries = entries;
	} else {
		int focus = -1;
		for (size_t i = 0; i < fRows.size(); i++) {
			if (fRows[i]->IsFocus())
				focus = i;
		}
		while (BLayoutItem* const item
				= fList->GroupLayout()->RemoveItem((int32)0)) {
			BView* const view = item->View();
			view->RemoveSelf();
			delete view;
		}
		fRows.clear();
		fMore = NULL;
		fEntries = entries;
		fSharpRows.assign(entries.size(), false);
		fPictureMark = -1;
		int group = -1;
		for (size_t i = 0; i < entries.size(); i++) {
			const Entry& entry = entries[i];
			if (entry.group != group && entry.group != kFound) {
				GlassLabel* const title = new GlassLabel(
					entry.group == kGuests ? B_TRANSLATE("Known guests")
					: entry.group == kOwnNames
						? B_TRANSLATE("Names you gave")
						: B_TRANSLATE("Has a wish"));
				title->SetFont(be_bold_font);
				fList->GroupLayout()->AddView(title);
			}
			group = entry.group;
			BMessage* const message = new BMessage(kMsgChosen);
			message->AddInt32("person", entry.person);
			message->AddInt32("known", entry.known);
			PersonRow* const row = new PersonRow(entry.look, entry.name,
				entry.note, message);
			row->SetTarget(this);
			fList->GroupLayout()->AddView(row);
			fRows.push_back(row);
		}
		BString note;
		if (more > 0) {
			static CountFormat format(B_TRANSLATE("{0, plural, "
				"one{# more. Type more of the name.} "
				"other{# more. Type more of the name.}}"));
			format.Format(note, (int64)more);
		} else if (entries.empty()) {
			note = wanted.IsEmpty() ? B_TRANSLATE("Type a name.")
				: B_TRANSLATE("Nobody here by that name.");
		}
		if (!note.IsEmpty()) {
			fMore = new GlassLabel(wrapped_text(note), true);
			fList->GroupLayout()->AddView(fMore);
		}
		if (!always)
			dress_views(fList);
		if (focus >= 0 && !fRows.empty())
			fRows[std::min(focus, (int)fRows.size() - 1)]->MakeFocus(true);
		Window()->PostMessage(kMsgPanelSized);
	}

	// The one that was chosen, as long as it is in the list
	const int chosen = chosen_row(fEntries, fChosen, fChosenGuest);
	const bool there = chosen >= 0;
	for (size_t i = 0; i < fRows.size(); i++)
		fRows[i]->SetValue((int)i == chosen ? B_CONTROL_ON : B_CONTROL_OFF);
	const bool here = there && world.FindPerson(fChosen) != NULL;
	if (fShow->IsEnabled() != there)
		fShow->SetEnabled(there);
	if (fFollowButton->IsEnabled() != here)
		fFollowButton->SetEnabled(here);
	_ShowPortraits();
}


void
InfoPanel::_ShowPortraits()
{
	Shelf* const shelf = fTower->Pictures();
	if (shelf == NULL || shelf->Changes() == fPictureMark)
		return;
	const int changes = shelf->Changes();
	float scale = 1;
	if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
		scale = 1;
	for (size_t i = 0; i < fRows.size(); i++) {
		if (fSharpRows[i])
			continue;
		const int side = (int)roundf(fRows[i]->PortraitSide() * scale);
		bool sharp = false;
		BBitmap* const bitmap = person_bitmap(*shelf, fRows[i]->Look(), side,
			side, &sharp);
		if (bitmap != NULL)
			fRows[i]->SetPortrait(bitmap);
		fSharpRows[i] = sharp;
	}
	fPictureMark = changes;
}


void
InfoPanel::_ChoosePerson(const BMessage& message)
{
	fChosen = message.GetInt32("person", -1);
	fChosenGuest = message.GetInt32("known", -1);
	if (message.GetBool("open", false)) {
		BMessenger(this).SendMessage(kMsgShowChosen);
		return;
	}
	fTower->LockWorld();
	_RefreshPeople(fTower->TheWorld());
	fTower->UnlockWorld();
}


void
InfoPanel::ShowTasks()
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	_Begin(kTasksPage, -1);
	_BuildTasks(world);
	_RefreshTasks(world);
	fTower->UnlockWorld();
	_End();
}


// As a double click on the person that is chosen; without one on the first
bool
InfoPanel::OpenChosen(bool first)
{
	if (fWhat != kPeoplePage
		|| row_to_open(fEntries, fChosen, fChosenGuest, first) < 0) {
		return false;
	}
	BMessenger(this).SendMessage(kMsgShowChosen);
	return true;
}


uint32
InfoPanel::_TasksMark(const World& world)
{
	uint32 mark = world.HasTasks() + 2 * (world.GuideStep() > 0)
		+ 4 * world.FreeCars();
	for (const Task& task : world.Tasks())
		mark = mark * 131 + task.kind * 17 + task.goal;
	return mark;
}


void
InfoPanel::_BuildTasks(const World& world)
{
	_SetTitle(B_TRANSLATE("Assignments"));
	fMark = _TasksMark(world);
	if (!world.HasTasks()) {
		_AddNote(B_TRANSLATE("Three at a time. All of them pay."));
		_AddButton(B_TRANSLATE("Start with assignments"), kMsgTasksOn, true);
		return;
	}
	for (size_t i = 0; i < world.Tasks().size(); i++) {
		BMessage* const message = new BMessage(kMsgTask);
		message->AddInt32("index", i);
		TaskCard* const card = new TaskCard(world.Tasks()[i], message);
		card->SetTarget(this);
		GroupLayout()->AddView(card);
		fTasks.push_back(card);
	}
	if (world.FreeCars() > 0) {
		static CountFormat format(B_TRANSLATE("{0, plural, "
			"one{You have # free elevator car. Add it on the page of an "
			"elevator.} other{You have # free elevator cars. Add them on "
			"the page of an elevator.}}"));
		BString text;
		format.Format(text, world.FreeCars());
		_AddNote(text);
	}
	if (world.Tasks().empty()) {
		_AddNote(world.GuideStep() > 0
			? B_TRANSLATE("They start after the tour.")
			: B_TRANSLATE("There are none right now."));
		return;
	}
	_AddNote(B_TRANSLATE("Click an assignment to swap it, once a day."));
	fSwap = _AddButton(B_TRANSLATE("Choose another"), kMsgSwapTask);
}


void
InfoPanel::_RefreshTasks(const World& world)
{
	const std::vector<Task>& tasks = world.Tasks();
	for (size_t i = 0; i < fTasks.size() && i < tasks.size(); i++) {
		fTasks[i]->SetTask(tasks[i]);
		fTasks[i]->SetValue((int)i == fTask ? B_CONTROL_ON : B_CONTROL_OFF);
	}
	if (fSwap != NULL) {
		const bool can = fTask >= 0 && fTask < (int)tasks.size()
			&& !tasks[fTask].done && world.CanSwapTask();
		if (fSwap->IsEnabled() != can)
			fSwap->SetEnabled(can);
	}
}


// #pragma mark - what is done with it


// The least width of a view with all that is in it. A view with an explicit
// size does not say that something in it needs more.
static float
least_width(BView* view)
{
	BGroupLayout* const group = dynamic_cast<BGroupLayout*>(
		view->GetLayout());
	if (group == NULL)
		return view->MinSize().width;
	// Not MinSize() of the row itself: a row is set to the width of the panel,
	// so that says nothing about what is in it.
	const bool across = group->Orientation() == B_HORIZONTAL;
	float all = 0;
	int count = 0;
	for (int32 i = 0; i < group->CountItems(); i++) {
		BLayoutItem* const item = group->ItemAt(i);
		if (!item->IsVisible())
			continue;
		const float width = item->View() != NULL ? least_width(item->View())
			: item->MinSize().width;
		all = across ? all + width + 1 : std::max(all, width);
		count++;
	}
	if (across)
		all += std::max(0, count - 1) * floorf(group->Spacing()) - 1;
	return all;
}


// Writes what does not fit on the page that was just made, and tells how wide
// it is.
float
InfoPanel::_CheckWidth(const char* page)
{
	const float room = panel_width();
	float widest = 0;
	for (int32 i = 0; i < GroupLayout()->CountItems(); i++) {
		BView* const view = GroupLayout()->ItemAt(i)->View();
		if (view == NULL)
			continue;
		const float width = least_width(view);
		if (width > room) {
			printf("page %s at %g points: %s needs %g of %g, TOO WIDE\n",
				page, be_plain_font->Size(), view->Name(), width, room);
		}
		widest = std::max(widest, width);
	}
	for (const Line& line : fLines) {
		const float width = least_width(line.value->Parent())
			- line.value->MinSize().width
			+ ceilf(line.value->StringWidth(line.value->Text()));
		if (width > room) {
			printf("page %s at %g points: \"%s\" needs %g of %g, CUT\n",
				page, be_plain_font->Size(), line.value->Text(), width,
				room);
		}
	}
	return widest;
}


// For TOWERUP_PANELS: every kind of page, also of what is not in the tower,
// with a font of 12 to 21 points
void
InfoPanel::CheckPages()
{
	BFont* const fonts[] = { const_cast<BFont*>(be_plain_font),
		const_cast<BFont*>(be_bold_font) };
	const float sizes[] = { fonts[0]->Size(), fonts[1]->Size() };
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	for (int points = 12; points <= 21; points++) {
		for (BFont* const font : fonts)
			font->SetSize(points);
		_SetSizes();
		float widest = 0;
		int count = 0;
		const auto check = [&](const char* page) {
			widest = std::max(widest, _CheckWidth(page));
			count++;
		};
		_Begin(kTower, -1);
		_BuildTower(world);
		_RefreshTower(world);
		check("tower");
		for (int guest = 0; guest < kKnownGuests; guest++) {
			_Begin(kKnown, guest);
			_BuildKnown(world, (KnownGuest)guest);
			_RefreshKnown(world);
			check("known guest");
		}
		_Begin(kPeoplePage, -1);
		_BuildPeople();
		_RefreshPeople(world, true);
		check("people");
		_Begin(kTasksPage, -1);
		_BuildTasks(world);
		_RefreshTasks(world);
		check("assignments");

		Room room = {};
		room.id = -1;
		room.floor = 105;
		room.x = 100;
		room.rent = 3;
		room.earned = -8888888;
		for (const auto& pair : world.People()) {
			if (room.people.size() < kMostPeople)
				room.people.push_back(pair.first);
		}
		for (int kind = 0; kind < kRoomKinds; kind++) {
			room.kind = (RoomKind)kind;
			for (const RoomState state : { kEmpty, kUsed, kDirty, kVermin }) {
				if (state >= kDirty && !is_hotel(room.kind))
					continue;
				room.state = state;
				room.household = (Household)((kind * 2 + state)
					% kHouseholds);
				// What was found, and the same open
				for (const int look : { 0, 1 }) {
					if (look > 0 && !is_find(room.kind))
						break;
					room.look = look;
					_Begin(kRoom, -1);
					_BuildRoom(world, room);
					_RefreshRoom(world, room);
					check(room_name(room.kind));
					_SetLine(kLineState, B_TRANSLATE("No way to walk here"));
					check(room_name(room.kind));
				}
				room.look = 0;
			}
			if (World::CanRemodel(room.kind)) {
				_Begin(kRemodelPage, -1);
				_BuildRemodel(world, room);
				_RefreshRemodel(world, room);
				check("remodel");
			}
		}
		for (int look = 0; look < kPetLooks && !world.People().empty();
				look++) {
			Pet pet = Pet();
			pet.id = -1;
			pet.look = look;
			pet.name = look;
			pet.person = world.People().begin()->first;
			_Begin(kPetPage, -1);
			_BuildPet(world, pet);
			_RefreshPet(world, pet);
			check("pet");
		}
		for (const auto& pair : world.Lifts()) {
			Lift lift = pair.second;
			while (lift.cars.size() < 8)
				lift.cars.push_back(lift.cars[0]);
			for (const int broken : { 0, world.Now() + 500 }) {
				lift.broken = broken;
				lift.served = world.Day() - 40;
				_Begin(kLiftShaft, -1);
				_BuildLift(lift);
				_RefreshLift(lift);
				check(lift_name(lift.kind));
			}
		}
		// Everyone does something else.
		int people = 0;
		for (const auto& pair : world.People()) {
			if (people++ == 60)
				break;
			_Begin(kPerson, -1);
			_BuildPerson(world, pair.second);
			_RefreshPerson(world, pair.second);
			check("person");
		}
		printf("pages at %d points: %d checked, the widest is %g of %g\n",
			points, count, widest, panel_width());
	}
	fTower->UnlockWorld();
	fflush(stdout);
	for (int i = 0; i < 2; i++)
		fonts[i]->SetSize(sizes[i]);
	_SetSizes();
	ShowTower();
}


void
InfoPanel::Refresh()
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Room* const room = fWhat == kRoom || fWhat == kRemodelPage
		? world.FindRoom(fId) : NULL;
	const Lift* const lift = fWhat == kLiftShaft ? world.FindLift(fId) : NULL;
	const Person* const person = fWhat == kPerson ? world.FindPerson(fId)
		: NULL;
	const Pet* const pet = fWhat == kPetPage ? world.FindPet(fId) : NULL;
	bool again = false;
	bool gone = false;
	bool other = false;
	bool longer = false;
	if (room != NULL && fWhat == kRemodelPage) {
		// The page goes when the builders can no longer come.
		again = !world.CanRemodel(*room, kPaintWork)
			|| world.PlanFor(fId) != NULL;
		if (!again)
			_RefreshRemodel(world, *room);
	} else if (pet != NULL)
		_RefreshPet(world, *pet);
	else if (room != NULL) {
		// Someone came or left
		other = _CountOf(world, *room) != fCounted;
		_RefreshRoom(world, *room);
	} else if (lift != NULL) {
		// Made longer, or it has other cars
		longer = fLiftMark != _Mark(*lift);
		_RefreshLift(*lift);
	} else if (person != NULL)
		_RefreshPerson(world, *person);
	else if (fWhat == kKnown) {
		again = (int)fMark != world.StoryOf((KnownGuest)fId).step;
		_RefreshKnown(world);
	} else if (fWhat == kPeoplePage)
		_RefreshPeople(world);
	else if (fWhat == kTasksPage) {
		again = fMark != _TasksMark(world);
		if (!again)
			_RefreshTasks(world);
	} else if (fWhat == kTower) {
		again = fMark != _Mark(world);
		if (!again)
			_RefreshTower(world);
	} else
		gone = fWhat != kNothing;
	if (!gone && fWhat != kTower)
		_ShowPicture();
	fTower->UnlockWorld();
	if (gone) {
		fWhat = kNothing;
		Window()->PostMessage(kMsgCloseInfo);
	} else if (again)
		ShowAgain();
	else if (other || longer)
		ShowAgain();
}


// Who is in a car, and where they get out
void
InfoPanel::_ShowRiders(int car)
{
	BPopUpMenu* const menu = new BPopUpMenu("riders", false, false);
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Lift* const lift = world.FindLift(fId);
	if (lift != NULL && car >= 0 && car < (int)lift->cars.size()) {
		for (const int id : lift->cars[car].riders) {
			const Person* const person = world.FindPerson(id);
			if (person == NULL)
				continue;
			BMessage* const show = new BMessage(kMsgShow);
			show->AddInt32("person", id);
			menu->AddItem(new BMenuItem(full_name(*person)
				<< "  \xC2\xB7  " << floor_text(person->exitFloor), show));
		}
	}
	fTower->UnlockWorld();
	menu->SetTargetForItems(Window());
	menu->SetAsyncAutoDestruct(true);
	if (car < 0 || car >= (int)fRiders.size() || menu->CountItems() == 0) {
		delete menu;
		return;
	}
	const BRect frame = fRiders[car]->ConvertToScreen(
		fRiders[car]->Bounds());
	menu->Go(frame.LeftBottom() + BPoint(0, 2), true, false, frame, true);
}


void
InfoPanel::MessageReceived(BMessage* message)
{
	if (message->what == B_SCREEN_CHANGED) {
		// Another scale needs another picture.
		fSharp = false;
		fPictureMark = -1;
		BGroupView::MessageReceived(message);
		return;
	}
	if (message->what == B_FONTS_UPDATED) {
		_SetSizes();
		BGroupView::MessageReceived(message);
		// Not now: the views below still have to get this message.
		BMessenger(this).SendMessage(kMsgAgain);
		return;
	}
	if (message->what == kMsgAgain) {
		ShowAgain();
		return;
	}
	if (message->what == kMsgUndo) {
		// Of a name that is written, or else of the tower
		BTextView* const text = dynamic_cast<BTextView*>(
			Window()->CurrentFocus());
		if (text != NULL)
			text->Undo(be_clipboard);
		else
			Window()->PostMessage(kMsgUndo);
		return;
	}
	if (message->what == kMsgRiders) {
		_ShowRiders(message->GetInt32("car", -1));
		return;
	}
	if (message->what == kMsgRent) {
		if (fRent == NULL)
			return;
		BPopUpMenu* const menu = new BPopUpMenu("rents");
		for (int i = 0; i < 4; i++) {
			BMessage* const set = new BMessage(kMsgSetRent);
			set->AddInt32("room", fId);
			set->AddInt32("rent", i);
			BMenuItem* const item = new BMenuItem(rent_name(i), set);
			item->SetMarked(strcmp(item->Label(), fRent->Label()) == 0);
			menu->AddItem(item);
		}
		menu->SetTargetForItems(this);
		menu->SetAsyncAutoDestruct(true);
		const BRect frame = fRent->ConvertToScreen(fRent->Bounds());
		menu->Go(frame.LeftBottom() + BPoint(0, 2), true, false, frame, true);
		return;
	}
	if (message->what == kMsgCarHome) {
		// The floors where this shaft stops
		BPopUpMenu* const menu = new BPopUpMenu("floors", false, false);
		fTower->LockWorld();
		const Lift* const lift = fTower->TheWorld().FindLift(fId);
		const int32 car = message->GetInt32("car", -1);
		if (lift != NULL && car >= 0 && car < (int32)lift->cars.size()) {
			for (int floor = lift->top; floor >= lift->bottom; floor--) {
				if (!lift->StopsAt(floor))
					continue;
				BMessage* const set = new BMessage(kMsgSetHome);
				set->AddInt32("car", car);
				set->AddInt32("floor", floor);
				BMenuItem* const item = new BMenuItem(floor_text(floor),
					set);
				item->SetMarked(lift->cars[car].home == floor);
				menu->AddItem(item);
			}
		}
		fTower->UnlockWorld();
		menu->SetTargetForItems(this);
		menu->SetAsyncAutoDestruct(true);
		BPoint where;
		uint32 buttons;
		GetMouse(&where, &buttons, false);
		menu->Go(ConvertToScreen(where), true, false, true);
		return;
	}

	switch (message->what) {
		case kMsgReviews:
			fAllReviews = true;
			ShowAgain();
			return;

		case kMsgRemodel:
			ShowRemodel(fId);
			return;

		case kMsgLeaveWork:
			ShowRoom(fId);
			return;

		case kMsgWork:
		{
			const WorkKind work = (WorkKind)message->GetInt32("work",
				kPaintWork);
			if (fWhat != kRemodelPage || work == fWork)
				return;
			// Other pictures for the other class
			fWork = work;
			fNewLook = 0;
			fTower->LockWorld();
			const Room* const room = fTower->TheWorld().FindRoom(fId);
			if (room != NULL && (work == kLuxuryWork) == room->fine)
				fNewLook = (room->look + 1) % looks_of(room->kind, room->fine);
			fTower->UnlockWorld();
			ShowRemodel(fId);
			return;
		}

		case kMsgStyle:
		{
			if (fWhat != kRemodelPage)
				return;
			fNewLook = message->GetInt32("look", 0);
			const bool paints = fWork == kPaintWork;
			if (paints) {
				fTower->LockWorld();
				const Room* const room = fTower->TheWorld().FindRoom(fId);
				fWork = room != NULL && room->fine ? kLuxuryWork : kStyleWork;
				fTower->UnlockWorld();
			}
			Refresh();
			return;
		}

		case kMsgEverywhere:
			fEverywhere = fAll != NULL && fAll->Value() == B_CONTROL_ON;
			Refresh();
			return;

		case kMsgCharacter:
			fCharacter = message->GetInt32("character", 0);
			if (fChoose != NULL) {
				fChoose->SetLabel(character_choice((Character)fCharacter));
				fChoose->SetEnabled(fCharacter != 0);
			}
			return;

		case kMsgSearch:
			if (fSearch != NULL) {
				fTower->LockWorld();
				_RefreshPeople(fTower->TheWorld());
				fTower->UnlockWorld();
			}
			return;

		case kMsgChosen:
			_ChoosePerson(*message);
			return;

		case kMsgSearched:
			OpenChosen(true);
			break;

		case kMsgShowChosen:
		case kMsgFollowChosen:
		{
			// It may have left the list since the click.
			if (fWhat == kPeoplePage
				&& chosen_row(fEntries, fChosen, fChosenGuest) < 0) {
				return;
			}
			if (fChosen < 0) {
				if (fChosenGuest >= 0)
					ShowKnown(fChosenGuest);
				return;
			}
			BMessage show(kMsgShow);
			show.AddInt32("person", fChosen);
			show.AddBool("follow", message->what == kMsgFollowChosen);
			Window()->PostMessage(&show);
			return;
		}

		case kMsgTask:
			fTask = message->GetInt32("index", -1);
			fTower->LockWorld();
			_RefreshTasks(fTower->TheWorld());
			fTower->UnlockWorld();
			return;

		default:
			break;
	}

	if (message->what == kMsgMoveRoom) {
		BMessage move(kMsgMoveRoom);
		move.AddInt32("room", fId);
		Window()->PostMessage(&move);
		return;
	}

	fTower->LockWorld();
	World& world = fTower->TheWorld();
	Room* const room = fWhat == kRoom || fWhat == kRemodelPage
		? world.FindRoom(fId) : NULL;
	Pet* const pet = fWhat == kPetPage ? world.FindPet(fId) : NULL;
	Lift* const lift = fWhat == kLiftShaft ? world.FindLift(fId) : NULL;
	Person* const person = fWhat == kPerson ? world.FindPerson(fId) : NULL;
	bool known = true;
	bool again = false;
	const int64_t before = world.Money();
	switch (message->what) {
		case kMsgChooseCharacter:
			world.Choose((Character)fCharacter);
			again = true;
			break;

		case kMsgSwapTask:
			world.SwapTask(fTask);
			fTask = -1;
			again = true;
			break;

		case kMsgTasksOn:
			world.SetTasks(true);
			again = true;
			break;

		case kMsgSetRent:
			// The page may show something else by now.
			world.SetRent(message->GetInt32("room", -1),
				message->GetInt32("rent", 1));
			break;

		case kMsgStartWork:
			if (room != NULL && fWhat == kRemodelPage) {
				again = world.Remodel(fId, fWork, fWork == kPaintWork
					? room->look : fNewLook, fEverywhere);
			}
			break;

		case kMsgStopPlan:
			if (room != NULL) {
				world.StopPlan(room->kind);
				again = true;
			}
			break;

		case kMsgOpenFind:
			if (room != NULL)
				again = world.OpenFind(fId);
			break;

		case kMsgSellGold:
			if (room != NULL)
				world.SellGold(fId);
			break;

		case kMsgFilm:
		case kMsgGrandFilm:
			if (room != NULL)
				world.ShowFilm(fId, message->what == kMsgGrandFilm);
			break;

		case kMsgProgram:
			break;

		case kMsgPlay:
			if (room != NULL && fProgram != NULL
				&& world.ShowPlay(fId, fProgram->Value() == 1)) {
				again = true;
			}
			break;

		case kMsgRenew:
			if (room != NULL) {
				world.Renew(fId);
				again = true;
			}
			break;

		case kMsgMoreCars:
		case kMsgFewerCars:
			if (lift != NULL) {
				if (message->what == kMsgMoreCars)
					world.AddCar(fId);
				else
					world.RemoveCar(fId);
				again = true;
			}
			break;

		case kMsgSetHome:
		{
			const int32 car = message->GetInt32("car", -1);
			const int32 floor = message->GetInt32("floor", 0);
			if (lift != NULL && car >= 0 && car < (int32)lift->cars.size()
				&& lift->StopsAt(floor)) {
				lift->cars[car].home = floor;
				again = true;
			}
			break;
		}

		case kMsgDays:
			break;

		case kMsgPlan:
		{
			const int32 part = message->GetInt32("part", -1);
			if (lift != NULL && part >= 0 && part < kDayParts) {
				lift->plan[fDays->Value()][part]
					= message->GetInt32("cars", 8);
			}
			break;
		}

		case kMsgFirst:
			if (lift != NULL) {
				world.SetFirst(fId, fDays->Value() == 1,
					message->GetInt32("part", -1),
					message->GetInt32("way", 0));
			}
			break;

		case kMsgLonger:
		case kMsgTrack:
			if (room != NULL) {
				world.ExtendStation(message->what == kMsgTrack);
				again = true;
			}
			break;

		case kMsgRepair:
			if (lift != NULL && lift->broken > 0) {
				if (world.RepairLift())
					again = true;
				else {
					BMessage no(kMsgBuilt);
					no.AddInt32("result", kNoMoney);
					Window()->PostMessage(&no);
				}
			}
			break;

		case kMsgStop:
			if (lift != NULL) {
				const int32 floor = message->GetInt32("floor", 0);
				const bool on = message->GetBool("on", true);
				const int rooms = on ? 0 : world.CutOff(fId, lift->bottom,
					lift->top, floor);
				if (rooms > 0) {
					// The window asks first.
					BMessage asks(kMsgCutOff);
					asks.AddInt32("rooms", rooms);
					asks.AddInt32("lift", fId);
					asks.AddInt32("floor", floor);
					Window()->PostMessage(&asks);
				} else
					world.SetStop(fId, floor, on);
			}
			break;

		case kMsgFollow:
			if (person != NULL || pet != NULL) {
				const bool follows = fTower->Followed() != fId;
				fTower->Follow(follows ? fId : -1);
				_ShowFollowed(follows);
			}
			break;

		case kMsgName:
			if (fName != NULL) {
				_SetName(fName->Text());
				fShowsName = true;
				again = true;
			}
			break;

		default:
			known = false;
			break;
	}
	const bool paid = known && world.Money() != before;
	fTower->UnlockWorld();
	if (!known) {
		BGroupView::MessageReceived(message);
		return;
	}
	if (paid) {
		BMessage built(kMsgBuilt);
		built.AddInt32("result", kBuilt);
		Window()->PostMessage(&built);
	}
	if (again && lift != NULL)
		ShowLift(fId);
	else if (again && person != NULL)
		ShowPerson(fId);
	else if (again && pet != NULL)
		ShowPet(fId);
	else if (again && room != NULL)
		ShowRoom(fId);
	else
		Refresh();
}
