/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "StatsParts.h"

#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <LayoutUtils.h>
#include <ScrollBar.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <stdlib.h>

#include <OverlayScrollView.h>
#include <R5UI.h>
#include <Themes.h>

#include "GlassTiles.h"
#include "PageViews.h"
#include "Panel.h"
#include "Texts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "StatsParts"


using BAppearanceKit::B_THEME_CORNER_CONTROL;
using BAppearanceKit::BOverlayScrollView;
using BAppearanceKit::theme_corner_radius;


static const float kEdge = 13;		// in a card, with a font of 12
static const int kSeasons = 4;


static float
unit()
{
	return be_plain_font->Size() / 12;
}


static BFont
font_of(float part, bool bold = false)
{
	BFont font(bold ? be_bold_font : be_plain_font);
	font.SetSize(roundf(be_plain_font->Size() * part * 2) / 2);
	return font;
}


static float
ascent_of(const BFont& font)
{
	font_height height;
	font.GetHeight(&height);
	return ceilf(height.ascent);
}


static float
line_of(const BFont& font)
{
	font_height height;
	font.GetHeight(&height);
	return ceilf(height.ascent) + ceilf(height.descent);
}


enum {
	kAtLeft = 0,
	kAtRight,
	kInMiddle
};


// Cut off when it is wider than `room`; `top` is that of the line.
static void
draw_text(BView* view, const BFont& font, const BString& text, float x,
	float top, rgb_color color, int side = kAtLeft, float room = 1e6f)
{
	BString shown(text);
	font.TruncateString(&shown, B_TRUNCATE_END, room);
	const float wide = side == kAtLeft ? 0 : ceilf(font.StringWidth(shown));
	view->SetFont(&font);
	view->SetHighColor(color);
	view->SetDrawingMode(B_OP_OVER);
	view->DrawString(shown, BPoint(side == kAtLeft ? x : side == kAtRight
		? x - wide : roundf(x - wide / 2), top + ascent_of(font)));
	view->SetDrawingMode(B_OP_COPY);
}


static void
draw_line(BView* view, float left, float right, float y, bool strong = false)
{
	rgb_color color = panel_text_color();
	color.alpha = has_high_contrast() ? 160 : strong ? 90 : 38;
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	view->SetHighColor(color);
	view->StrokeLine(BPoint(left, y), BPoint(right, y));
	view->PopState();
}


static rgb_color
tone_color(Tone tone)
{
	return tone == kGoodTone ? good_color() : tone == kBadTone ? bad_color()
		: quiet_text_color();
}


// #pragma mark - IconShelf


IconShelf::IconShelf(float side)
	:
	fGivenSide(side),
	fScale(1),
	fMade(0)
{
}


IconShelf::~IconShelf()
{
}


float
IconShelf::Side() const
{
	return roundf(fGivenSide * unit());
}


void
IconShelf::Draw(BView* view, IconName icon, BPoint where)
{
	if (icon == kNoIcon)
		return;
	if (r5_window_scale(view->Window(), &fScale) != B_OK || fScale <= 0)
		fScale = 1;
	const float pixels = roundf(Side() * fScale);
	if (pixels != fMade)
		fIcons.clear();
	fMade = pixels;
	std::unique_ptr<BBitmap>& picture = fIcons[icon];
	if (picture == NULL)
		picture.reset(icon_bitmap(icon, pixels));
	if (picture == NULL)
		return;
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	view->SetOrigin(where);
	GlassTiles::draw_frame(view, picture.get(), fScale);
	view->PopState();
}


// #pragma mark - Tile


Tile::Tile()
	:
	BView("tile", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fIcon(kNoIcon),
	fTone(kPlainTone),
	fIcons(24)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
Tile::Set(IconName icon, const BString& name, const BString& value,
	const BString& note, Tone tone)
{
	if (icon == fIcon && name == fTitle && value == fValue && note == fNote
		&& tone == fTone) {
		return;
	}
	fIcon = icon;
	fTitle = name;
	fValue = value;
	fNote = note;
	fTone = tone;
	Invalidate();
}


void
Tile::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	draw_card(this, bounds);
	const float edge = roundf(kEdge * unit());
	const float wide = bounds.Width() + 1 - 2 * edge;
	const float beside = wide - fIcons.Side() - roundf(6 * unit());
	const BFont large = font_of(1.75f, true);
	const float high = 2 * line_of(be_plain_font) + line_of(large);
	float top = floorf((bounds.Height() + 1 - high) / 2);
	draw_text(this, be_plain_font, fTitle, edge, top, quiet_text_color(),
		kAtLeft, beside);
	top += line_of(be_plain_font);
	// A long one gets smaller before it is cut off.
	BFont font(large);
	while (font.StringWidth(fValue) > beside
		&& font.Size() > be_plain_font->Size() * 1.2f) {
		font.SetSize(font.Size() - 1);
	}
	draw_text(this, font, fValue, edge, top + ascent_of(large)
		- ascent_of(font), panel_text_color(), kAtLeft, wide);
	top += line_of(large);
	draw_text(this, be_plain_font, fNote, edge, top, tone_color(fTone),
		kAtLeft, wide);
	fIcons.Draw(this, fIcon, BPoint(bounds.right + 1 - edge - fIcons.Side(),
		roundf(10 * unit())));
}


BSize
Tile::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(roundf(90 * unit()), roundf(83 * unit())));
}


BSize
Tile::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, roundf(83 * unit())));
}


BSize
Tile::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
		BSize(roundf(90 * unit()), roundf(83 * unit())));
}


// #pragma mark - Chart


Chart::Chart(const char* title, bool bars)
	:
	BView("chart", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fTitle(title),
	fBars(bars),
	fUnit(kCount),
	fFirst(0),
	fAt(-1)
{
	std::fill(fSeasons, fSeasons + kSeasons, kSpring);
}


void
Chart::AttachedToWindow()
{
	BView::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
Chart::Set(const std::vector<double>& values, int first, const World& world)
{
	// Another place may have other seasons.
	bool same = values == fValues && first == fFirst;
	for (int i = 0; i < kSeasons; i++) {
		same = same && fSeasons[i] == world.SeasonOfQuarter(i);
		fSeasons[i] = world.SeasonOfQuarter(i);
	}
	if (same)
		return;
	fValues = values;
	fFirst = first;
	if (fAt >= (int)fValues.size())
		fAt = -1;
	Invalidate();
}


BString
Chart::_Text(double value) const
{
	BString text;
	switch (fUnit) {
		case kThousands:
			return money_text((int64)value);
		case kPercent:
			text = B_TRANSLATE_COMMENT("%number%%", "for example 78%");
			text.ReplaceFirst("%number%",
				number_text((int64)round(value * 100)));
			return text;
		case kMinutes:
			return minutes_text(value);
		default:
			return number_text((int64)value);
	}
}


// What stands beside a line of the grid
static double
nice_step(double most, int steps)
{
	const double rough = std::max(most, 0.000000001) / steps;
	const double power = pow(10, floor(log10(rough)));
	for (const double factor : { 1.0, 2.0, 2.5, 5.0, 10.0 }) {
		if (factor * power >= rough)
			return factor * power;
	}
	return 10 * power;
}


BRect
Chart::_Plot() const
{
	const float edge = roundf(kEdge * unit());
	const BFont small = font_of(0.92f);
	BRect plot(Bounds());
	plot.left += edge + roundf(44 * unit());
	plot.right -= edge + roundf((fBars ? 14 : 44) * unit());
	plot.top += edge + line_of(be_bold_font) + line_of(small)
		+ roundf(4 * unit());
	plot.bottom -= edge + line_of(small) + roundf(4 * unit());
	return plot;
}


// The middle of a season
float
Chart::_X(size_t at) const
{
	const BRect plot = _Plot();
	if (fBars) {
		// A few bars do not fill the whole width.
		const size_t count = std::max((size_t)12, fValues.size());
		return plot.left + (at + 0.5f) * plot.Width() / count;
	}
	return fValues.size() < 2 ? plot.left
		: plot.left + at * plot.Width() / (fValues.size() - 1);
}


void
Chart::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	draw_card(this, bounds);
	const float edge = roundf(kEdge * unit());
	const BFont small = font_of(0.92f);
	const double divide = fUnit == kThousands ? 1000 : fUnit == kPercent
		? 0.01 : fUnit == kMinutes ? 2.5 : 1;

	draw_text(this, be_bold_font, fTitle, edge, edge - 2, panel_text_color());
	const float titled = edge + ceilf(be_bold_font->StringWidth(fTitle))
		+ roundf(6 * unit());
	if (fAt >= 0) {
		// "Summer, year 2: 340", at the right of the title
		BString text(B_TRANSLATE_COMMENT("%season%, year %year%: %value%",
			"what a season brought"));
		const int season = fFirst + fAt;
		text.ReplaceFirst("%season%", season_name(fSeasons[season
			% kSeasons]));
		text.ReplaceFirst("%year%", number_text(season / kSeasons + 1));
		text.ReplaceFirst("%value%", _Text(fValues[fAt]));
		draw_text(this, be_plain_font, text, bounds.right + 1 - edge,
			edge - 2, panel_text_color(), kAtRight,
			bounds.right + 1 - edge - titled);
	} else if (fUnit != kCount) {
		draw_text(this, be_plain_font, fUnit == kThousands
				? BString("\xC3\x97 ") << money_text(1000)
				: BString(fUnit == kPercent ? "%"
					: B_TRANSLATE_COMMENT("minutes", "a unit")),
			titled, edge - 2, quiet_text_color(), kAtLeft,
			bounds.right + 1 - edge - titled);
	}
	const BRect plot = _Plot();
	if (fValues.empty() || plot.Height() < roundf(20 * unit()))
		return;

	double most = 0;
	double least = 0;
	for (const double value : fValues) {
		most = std::max(most, value / divide);
		least = std::min(least, value / divide);
	}
	if (most - least < 4)
		most = least + 4;
	const int steps = plot.Height() > 90 * unit() ? 4 : 2;
	const double step = std::max(1.0, nice_step(most - least, steps));
	const double low = floor(least / step) * step;
	const double high = ceil(most / step) * step;
	const auto y_of = [&](double value) {
		return roundf(plot.bottom - (value - low) / (high - low)
			* plot.Height());
	};
	for (double line = low; line <= high + step / 2; line += step) {
		const float y = y_of(line);
		draw_line(this, plot.left, plot.right, y, fabs(line) < step / 2);
		draw_text(this, small, number_text((int64)round(line)),
			plot.left - roundf(8 * unit()), y - roundf(line_of(small) / 2),
			quiet_text_color(), kAtRight);
	}
	// Each year where it begins, as many as fit
	float free = -1e6f;
	for (size_t i = 0; i < fValues.size(); i++) {
		const int season = fFirst + i;
		if (season % kSeasons != 0 && i > 0)
			continue;
		if (i == 0 && season % kSeasons == kSeasons - 1
			&& fValues.size() > 1) {
			// The next year begins right beside it.
			continue;
		}
		BString text(B_TRANSLATE("Year %number%"));
		text.ReplaceFirst("%number%", number_text(season / kSeasons + 1));
		const float wide = ceilf(small.StringWidth(text));
		const float left = fBars ? roundf(_X(i) - plot.Width()
			/ std::max((size_t)12, fValues.size()) * 0.4f) : _X(i);
		if (left < free || left + wide > bounds.right - edge / 2)
			continue;
		draw_text(this, small, text, left, plot.bottom + roundf(5 * unit()),
			quiet_text_color());
		free = left + wide + roundf(10 * unit());
	}

	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	const size_t last = fValues.size() - 1;
	if (fBars) {
		const float slot = plot.Width() / std::max((size_t)12,
			fValues.size());
		const float half = std::max(1.0f, floorf(slot * 0.4f));
		const float radius = theme_corner_radius(B_THEME_CORNER_CONTROL) > 0
			? std::min(half, roundf(3 * unit())) : 0;
		for (size_t i = 0; i < fValues.size(); i++) {
			const double value = fValues[i] / divide;
			const float x = roundf(_X(i));
			BRect bar(x - half, y_of(std::max(0.0, value)), x + half,
				y_of(std::min(0.0, value)));
			if (value >= 0)
				bar.bottom -= 1;
			else
				bar.top += 1;
			if (bar.top > bar.bottom)
				continue;
			rgb_color color = value < 0 ? bad_color() : good_color();
			color.alpha = fAt >= 0 && fAt != (int)i ? 120 : 255;
			SetHighColor(color);
			// Only the end of it is round.
			const float corner = std::min(radius, bar.Height());
			r5_fill_round_rect(this, bar, corner, corner);
			if (corner > 0) {
				if (value >= 0)
					bar.top = bar.bottom - corner;
				else
					bar.bottom = bar.top + corner;
				if (color.alpha == 255)
					FillRect(bar);
			}
		}
	} else {
		SetHighColor(panel_accent_color());
		SetPenSize(2 * unit());
		SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		std::vector<BPoint> points;
		for (size_t i = 0; i < fValues.size(); i++)
			points.push_back(BPoint(_X(i), y_of(fValues[i] / divide)));
		if (points.size() > 1)
			StrokePolygon(&points[0], points.size(), false);
		SetPenSize(1);
		if (fAt >= 0) {
			rgb_color line = panel_text_color();
			line.alpha = 90;
			SetHighColor(line);
			StrokeLine(BPoint(roundf(_X(fAt)), plot.top),
				BPoint(roundf(_X(fAt)), plot.bottom));
			SetHighColor(panel_accent_color());
		}
		const float dot = roundf(4 * unit());
		const BPoint end = points[fAt >= 0 ? fAt : last];
		r5_fill_ellipse(this, BRect(end.x - dot, end.y - dot, end.x + dot,
			end.y + dot));
	}
	PopState();

	// The value of the season that goes on
	const double value = fValues[last] / divide;
	const BString text(number_text((int64)round(value)));
	const BFont bold = font_of(0.92f, true);
	if (fBars) {
		if (value >= 0) {
			draw_text(this, bold, text, _X(last), y_of(value)
				- line_of(bold) - 1, panel_text_color(), kInMiddle);
		}
	} else {
		draw_text(this, bold, text, _X(last) + roundf(9 * unit()),
			y_of(value) - roundf(line_of(bold) / 2), panel_text_color());
	}
}


void
Chart::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	int at = -1;
	if (transit != B_EXITED_VIEW && transit != B_OUTSIDE_VIEW) {
		float nearest = 1e6f;
		for (size_t i = 0; i < fValues.size(); i++) {
			const float far = fabsf(_X(i) - where.x);
			if (far < nearest) {
				nearest = far;
				at = i;
			}
		}
		const BRect plot = _Plot();
		if (nearest > std::max(20.0f, plot.Width() / 12))
			at = -1;
	}
	if (at != fAt) {
		fAt = at;
		Invalidate();
	}
}


BSize
Chart::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(roundf(200 * unit()), roundf(110 * unit())));
}


BSize
Chart::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


BSize
Chart::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
		BSize(roundf(400 * unit()), roundf(260 * unit())));
}


// #pragma mark - BarTable


BarTable::BarTable()
	:
	BView("money", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fIcons(20)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
BarTable::Set(const std::vector<Row>& rows)
{
	if (rows == fRows)
		return;
	const bool grew = rows.size() != fRows.size();
	fRows = rows;
	if (grew)
		InvalidateLayout();
	Invalidate();
}


void
BarTable::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	draw_card(this, bounds);
	const float edge = roundf(kEdge * unit());
	const float right = bounds.right + 1 - edge;
	int64 now = 0;
	int64 last = 0;
	int64 most = 1;
	int64 least = 0;
	for (const Row& row : fRows) {
		now += row.now;
		last += row.last;
		most = std::max(most, row.now);
		least = std::min(least, row.now);
	}
	float number = 0;
	for (const int64 value : { now, last, most, least, (int64)-8888888 }) {
		number = std::max(number, ceilf(be_bold_font->StringWidth(
			number_text(value))));
	}
	float names = 0;
	for (const Row& row : fRows)
		names = std::max(names, ceilf(be_plain_font->StringWidth(row.name)));
	const float gap = roundf(12 * unit());
	const float nameLeft = edge + fIcons.Side() + roundf(10 * unit());
	const float lastRight = right;
	const float nowRight = lastRight - number - gap;
	const float barLeft = nameLeft + names + gap;
	const float barRight = nowRight - number - gap;

	const int lines = fRows.size() + 2;
	const float high = std::min(roundf(27 * unit()),
		(bounds.Height() + 1 - 2 * roundf(8 * unit())) / lines);
	const float text = line_of(be_plain_font);
	const auto top_of = [&](int line) {
		return roundf(roundf(8 * unit()) + line * high + (high - text) / 2);
	};
	const rgb_color strong = panel_text_color();
	draw_text(this, be_bold_font, B_TRANSLATE("Money"), nameLeft, top_of(0),
		strong);
	draw_text(this, be_bold_font, B_TRANSLATE_COMMENT("Now",
		"this season, above numbers"), nowRight, top_of(0), strong, kAtRight);
	draw_text(this, be_bold_font, B_TRANSLATE_COMMENT("Before",
		"last season, above numbers"), lastRight, top_of(0), strong,
		kAtRight);
	const bool bars = barRight - barLeft > 40 * unit();
	const float zero = roundf(barLeft + (barRight - barLeft)
		* (double)-least / (most - least));
	for (size_t i = 0; i < fRows.size(); i++) {
		const Row& row = fRows[i];
		const float top = top_of(i + 1);
		fIcons.Draw(this, row.icon, BPoint(edge,
			roundf(top + (text - fIcons.Side()) / 2)));
		draw_text(this, be_plain_font, row.name, nameLeft, top,
			quiet_text_color());
		draw_text(this, be_plain_font, number_text(row.now), nowRight, top,
			strong, kAtRight);
		draw_text(this, be_plain_font, number_text(row.last), lastRight, top,
			quiet_text_color(), kAtRight);
		if (!bars || row.now == 0)
			continue;
		const float end = roundf(zero + (barRight - barLeft)
			* (double)row.now / (most - least));
		const float thick = roundf(10 * unit());
		BRect bar(std::min(zero, end), 0, std::max(zero, end), thick - 1);
		bar.OffsetBy(0, roundf(top + (text - thick) / 2));
		const float radius = theme_corner_radius(B_THEME_CORNER_CONTROL) > 0
			? std::min(roundf(3 * unit()), bar.Width() / 2) : 0;
		SetHighColor(row.now > 0 ? good_color() : bad_color());
		r5_fill_round_rect(this, bar, radius, radius);
	}
	const int total = fRows.size() + 1;
	draw_line(this, nameLeft, right, roundf(top_of(total) - (high - text) / 2),
		true);
	draw_text(this, be_bold_font, B_TRANSLATE("Total"), nameLeft,
		top_of(total), strong);
	draw_text(this, be_bold_font, number_text(now), nowRight, top_of(total),
		now < 0 ? bad_color() : strong, kAtRight);
	draw_text(this, be_plain_font, number_text(last), lastRight,
		top_of(total), quiet_text_color(), kAtRight);
}


BSize
BarTable::MinSize()
{
	const float line = std::max(line_of(be_plain_font), fIcons.Side());
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(roundf(300 * unit()), (std::max((size_t)9, fRows.size()) + 2)
			* line + 2 * roundf(8 * unit())));
}


BSize
BarTable::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


BSize
BarTable::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
}


// #pragma mark - LookList


enum {
	kMsgLook = 'look'
};


LookList::LookList()
	:
	BView("looks", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fIcons(24)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	for (int i = 0; i < kRows; i++) {
		BMessage* const message = new BMessage(kMsgLook);
		message->AddInt32("row", i);
		fButtons[i] = new BButton("show", B_TRANSLATE_COMMENT("Show",
			"go to it in the tower"), message);
		AddChild(fButtons[i]);
		fButtons[i]->Hide();
	}
}


void
LookList::AttachedToWindow()
{
	BView::AttachedToWindow();
	for (BButton* const button : fButtons)
		button->SetTarget(this);
}


void
LookList::Set(const std::vector<Row>& rows)
{
	bool same = rows.size() == fRows.size();
	for (size_t i = 0; same && i < rows.size(); i++) {
		same = rows[i].icon == fRows[i].icon && rows[i].name == fRows[i].name
			&& rows[i].note == fRows[i].note;
	}
	fRows = rows;
	if (same)
		return;
	for (int i = 0; i < kRows; i++) {
		const bool shows = i < (int)rows.size();
		if (shows && fButtons[i]->IsHidden(fButtons[i]))
			fButtons[i]->Show();
		else if (!shows && !fButtons[i]->IsHidden(fButtons[i]))
			fButtons[i]->Hide();
	}
	Invalidate();
}


void
LookList::MessageReceived(BMessage* message)
{
	if (message->what == kMsgLook) {
		const int32 row = message->GetInt32("row", -1);
		if (row >= 0 && row < (int32)fRows.size())
			Window()->PostMessage(&fRows[row].message);
	} else
		BView::MessageReceived(message);
}


BRect
LookList::_Row(int row) const
{
	const float edge = roundf(kEdge * unit());
	const float head = edge - 2 + line_of(be_bold_font) + roundf(7 * unit());
	const float high = std::min(roundf(49 * unit()),
		(Bounds().Height() + 1 - head - roundf(4 * unit())) / kRows);
	BRect frame(edge, roundf(head + row * high), Bounds().right - edge, 0);
	frame.bottom = roundf(head + (row + 1) * high) - 1;
	return frame;
}


void
LookList::DoLayout()
{
	for (int i = 0; i < kRows; i++) {
		const BRect row = _Row(i);
		const BSize size = fButtons[i]->PreferredSize();
		fButtons[i]->ResizeTo(size.width, size.height);
		fButtons[i]->MoveTo(row.right - size.width, roundf(row.top
			+ (row.Height() - size.height) / 2 + 1));
	}
}


void
LookList::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	draw_card(this, bounds);
	const float edge = roundf(kEdge * unit());
	draw_text(this, be_bold_font, B_TRANSLATE("Needs attention"), edge, edge - 2,
		panel_text_color());
	if (fRows.empty()) {
		draw_text(this, be_plain_font, B_TRANSLATE("No complaints."), edge,
			_Row(0).top + roundf(6 * unit()),
			quiet_text_color(), kAtLeft, bounds.Width() - 2 * edge);
		return;
	}
	const float text = line_of(be_plain_font);
	for (size_t i = 0; i < fRows.size() && i < (size_t)kRows; i++) {
		const BRect row = _Row(i);
		draw_line(this, row.left, row.right, row.top);
		const float top = roundf(row.top + (row.Height() - 2 * text) / 2) + 1;
		fIcons.Draw(this, fRows[i].icon, BPoint(row.left,
			roundf(row.top + (row.Height() - fIcons.Side()) / 2) + 1));
		const float left = row.left + fIcons.Side() + roundf(10 * unit());
		const float room = fButtons[i]->Frame().left - roundf(8 * unit())
			- left;
		draw_text(this, be_bold_font, fRows[i].name, left, top,
			panel_text_color(), kAtLeft, room);
		draw_text(this, be_plain_font, fRows[i].note, left, top + text,
			quiet_text_color(), kAtLeft, room);
	}
}


BSize
LookList::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(roundf(300 * unit()), roundf(33 * unit())
			+ kRows * (fButtons[0]->PreferredSize().height + 5)));
}


BSize
LookList::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


BSize
LookList::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
}


// #pragma mark - StatsTable


// Where the columns are, for the names and the rows alike
static void
draw_cells(BView* view, const std::vector<StatsTable::Column>& columns,
	const std::vector<BString>& cells, float top, bool head, int stars,
	int starColumn, const rgb_color* onBlue)
{
	const float edge = roundf(kEdge * unit());
	const float start = edge + roundf(34 * unit());
	const float wide = view->Bounds().Width() + 1 - edge - start;
	const float gap = roundf(10 * unit());
	float left = start;
	for (size_t i = 0; i < columns.size() && i < cells.size(); i++) {
		const float width = wide * columns[i].width;
		const bool strong = head || i == 0 || i == columns.size() - 1;
		const rgb_color color = onBlue != NULL ? *onBlue
			: strong ? panel_text_color() : quiet_text_color();
		const BFont& font = head || i == 0 ? *be_bold_font : *be_plain_font;
		float x = left;
		if (!head && (int)i == starColumn && stars > 0) {
			const BString text(stars_text(stars));
			draw_text(view, font, text, x, top, onBlue != NULL ? *onBlue
				: star_color());
			x += ceilf(font.StringWidth(text)) + roundf(5 * unit());
		}
		if (columns[i].side == B_ALIGN_RIGHT) {
			const float right = i + 1 == columns.size() ? left + width
				: left + width - gap;
			draw_text(view, font, cells[i], right, top, color, kAtRight,
				width);
		} else {
			draw_text(view, font, cells[i], x, top, color, kAtLeft,
				left + width - gap - x);
		}
		left += width;
	}
}


class StatsTable::Head : public BView {
public:
	Head(const std::vector<Column>& columns)
		:
		BView("head", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fColumns(columns)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	virtual BSize MinSize()
	{
		return BSize(roundf(300 * unit()), line_of(be_bold_font)
			+ roundf(12 * unit()));
	}

	virtual BSize MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, MinSize().height);
	}

	virtual BSize PreferredSize()
	{
		return MinSize();
	}

	virtual void Draw(BRect updateRect)
	{
		std::vector<BString> names;
		for (const Column& column : fColumns)
			names.push_back(column.name);
		draw_cells(this, fColumns, names, roundf(8 * unit()), true, 0, -1,
			NULL);
	}

private:
	const std::vector<Column> fColumns;
};


class StatsTable::Body : public BControl {
public:
	Body(const std::vector<Column>& columns, int starColumn,
		BMessage* message)
		:
		BControl("rows", "", message, B_WILL_DRAW | B_NAVIGABLE
			| B_FULL_UPDATE_ON_RESIZE),
		fColumns(columns),
		fStarColumn(starColumn),
		fChosen(-1),
		fIcons(22)
	{
	}

	virtual void AttachedToWindow()
	{
		BControl::AttachedToWindow();
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	int Chosen() const { return fChosen; }

	void Set(const std::vector<Row>& rows)
	{
		if (rows == fRows)
			return;
		const bool sized = rows.size() != fRows.size();
		fRows = rows;
		if (_At() < 0 && fChosen >= 0) {
			fChosen = -1;
			_Tell(false);
		}
		if (sized)
			InvalidateLayout();
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		const float high = _High();
		const float text = line_of(be_plain_font);
		const float edge = roundf(kEdge * unit());
		if (fRows.empty()) {
			draw_text(this, be_plain_font, B_TRANSLATE("Nothing yet"),
				edge + roundf(34 * unit()), roundf(5 * unit()),
				quiet_text_color());
			return;
		}
		const int first = std::max(0, (int)(updateRect.top / high));
		for (int i = first; i < (int)fRows.size()
				&& i * high <= updateRect.bottom; i++) {
			const Row& row = fRows[i];
			const bool on = row.id == fChosen;
			const rgb_color blue = panel_accent_color();
			const rgb_color label = r5_label_color_on(blue);
			if (on) {
				const float radius = theme_corner_radius(
					B_THEME_CORNER_CONTROL) > 0 ? roundf(6 * unit()) : 0;
				SetHighColor(blue);
				const float side = roundf(5 * unit());
				r5_fill_round_rect(this, BRect(side, i * high,
					Bounds().right - side, (i + 1) * high - 1), radius,
					radius);
			}
			fIcons.Draw(this, row.icon, BPoint(edge,
				roundf(i * high + (high - fIcons.Side()) / 2)));
			draw_cells(this, fColumns, row.cells,
				roundf(i * high + (high - text) / 2), false, row.stars,
				fStarColumn, on ? &label : NULL);
		}
		if (IsFocus())
			draw_ring(this, Bounds(), 0);
	}

	virtual void MouseDown(BPoint where)
	{
		const int row = (int)(where.y / _High());
		if (row < 0 || row >= (int)fRows.size())
			return;
		const BMessage* const message = Window()->CurrentMessage();
		_Choose(row, message != NULL && message->GetInt32("clicks", 1) == 2);
	}

	virtual void KeyDown(const char* bytes, int32 count)
	{
		const int at = _At();
		const int last = (int)fRows.size() - 1;
		switch (bytes[0]) {
			case B_UP_ARROW:
				_Choose(std::max(0, at - 1), false);
				break;
			case B_DOWN_ARROW:
				_Choose(std::min(last, at + 1), false);
				break;
			case B_HOME:
				_Choose(0, false);
				break;
			case B_END:
				_Choose(last, false);
				break;
			case B_ENTER:
			case B_SPACE:
				if (at >= 0)
					_Choose(at, bytes[0] == B_ENTER);
				break;
			default:
				BControl::KeyDown(bytes, count);
				break;
		}
	}

	virtual void MakeFocus(bool focus)
	{
		BControl::MakeFocus(focus);
		Invalidate();
	}

	virtual BSize MinSize()
	{
		return BSize(roundf(300 * unit()),
			std::max((size_t)1, fRows.size()) * _High() - 1);
	}

	virtual BSize MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, MinSize().height);
	}

	virtual BSize PreferredSize()
	{
		return MinSize();
	}

private:
	float _High() const
	{
		return std::max(roundf(31 * unit()), line_of(be_plain_font) + 4);
	}

	int _At() const
	{
		for (size_t i = 0; i < fRows.size(); i++) {
			if (fRows[i].id == fChosen)
				return i;
		}
		return -1;
	}

	void _Choose(int row, bool opens)
	{
		if (row < 0 || row >= (int)fRows.size())
			return;
		fChosen = fRows[row].id;
		Invalidate();
		BScrollBar* const bar = ScrollBar(B_VERTICAL);
		if (bar != NULL) {
			const float top = row * _High();
			const BRect seen = Bounds();
			if (top < seen.top)
				bar->SetValue(top);
			else if (top + _High() - 1 > seen.bottom)
				bar->SetValue(top + _High() - 1 - seen.Height());
		}
		_Tell(opens);
	}

	void _Tell(bool opens)
	{
		BMessage message(*Message());
		message.AddBool("open", opens);
		Invoke(&message);
	}

	const std::vector<Column> fColumns;
	const int			fStarColumn;
	std::vector<Row>	fRows;
	int					fChosen;	// an id, or -1
	IconShelf			fIcons;
};


StatsTable::StatsTable(const std::vector<Column>& columns, int starColumn,
	BMessage* message)
	:
	BGroupView(B_VERTICAL, 0)
{
	SetFlags(Flags() | B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE);
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fBody = new Body(columns, starColumn, message);
	BOverlayScrollView* const scroll = new BOverlayScrollView("rows", fBody,
		0, false, true, B_NO_BORDER);
	const float unit = be_plain_font->Size() / 12;
	GroupLayout()->SetInsets(1, 1, 1, roundf(6 * unit));
	GroupLayout()->AddView(new Head(columns), 0);
	GroupLayout()->AddView(scroll, 1);
	// It scrolls, so it may be lower than all of its rows.
	scroll->SetExplicitMinSize(BSize(roundf(300 * unit), roundf(60 * unit)));
	scroll->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


void
StatsTable::SetTarget(BHandler* target)
{
	fBody->SetTarget(target);
}


void
StatsTable::Set(const std::vector<Row>& rows)
{
	fBody->Set(rows);
}


int
StatsTable::Chosen() const
{
	return fBody->Chosen();
}


void
StatsTable::Draw(BRect updateRect)
{
	draw_card(this, Bounds());
}


BSize
StatsTable::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(roundf(300 * unit()), roundf(110 * unit())));
}


BSize
StatsTable::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
		BSize(roundf(600 * unit()), roundf(320 * unit())));
}
