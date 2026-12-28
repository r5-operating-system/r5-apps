/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "PageViews.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <Shape.h>
#include <Window.h>

#include <math.h>

#include <algorithm>

#include <R5UI.h>
#include <Themes.h>

#include "GlassTiles.h"
#include "Panel.h"
#include "PlayTexts.h"
#include "Texts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PageViews"


using BAppearanceKit::B_THEME_CORNER_CONTROL;
using BAppearanceKit::theme_corner_radius;


static float
unit()
{
	return be_plain_font->Size() / 12;
}


static font_height
height_of(const BFont* font)
{
	font_height height;
	font->GetHeight(&height);
	return height;
}


static float
line_height(const BFont* font)
{
	const font_height height = height_of(font);
	return ceilf(height.ascent + height.descent + height.leading);
}


static int
lines_of(const BString& text)
{
	int lines = 1;
	for (int32 i = 0; i < text.Length(); i++)
		lines += text[i] == '\n';
	return lines;
}


// Lines below each other; `top` is that of the first, and moves on.
static void
draw_lines(BView* view, const BString& text, const BFont* font, float left,
	float& top)
{
	view->SetFont(font);
	const float ascent = ceilf(height_of(font).ascent);
	const float high = line_height(font);
	int32 from = 0;
	while (from <= text.Length()) {
		int32 to = text.FindFirst('\n', from);
		if (to < 0)
			to = text.Length();
		BString line;
		text.CopyInto(line, from, to - from);
		view->DrawString(line, BPoint(left, top + ascent));
		top += high;
		from = to + 1;
	}
}


float
page_width()
{
	return roundf(be_plain_font->Size() * 24);
}


BString
wrapped_text(const char* text, float width, const BFont* font)
{
	if (font == NULL)
		font = be_plain_font;
	BString result;
	BString line;
	BString rest(text);
	while (!rest.IsEmpty()) {
		int32 end = rest.FindFirst(' ');
		if (end < 0)
			end = rest.Length();
		BString word(rest, end);
		rest.Remove(0, end + 1);
		BString longer(line);
		if (!line.IsEmpty())
			longer << " ";
		longer << word;
		if (!line.IsEmpty() && font->StringWidth(longer) > width) {
			result << line << "\n";
			line = word;
		} else
			line = longer;
	}
	return result << line;
}


// #pragma mark - PageItem


PageItem::PageItem(const char* name, BMessage* message)
	:
	BControl(name, "", message, B_WILL_DRAW | B_NAVIGABLE)
{
}


void
PageItem::AttachedToWindow()
{
	BControl::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
PageItem::_Send(bool opens)
{
	BMessage message(*Message());
	message.AddBool("open", opens);
	Invoke(&message);
}


void
PageItem::MouseDown(BPoint where)
{
	const BMessage* const message = Window()->CurrentMessage();
	if (IsEnabled())
		_Send(message != NULL && message->GetInt32("clicks", 1) == 2);
}


void
PageItem::KeyDown(const char* bytes, int32 count)
{
	if (bytes[0] == B_SPACE || bytes[0] == B_ENTER) {
		if (IsEnabled())
			_Send(bytes[0] == B_ENTER);
	} else
		BView::KeyDown(bytes, count);
}


void
PageItem::MakeFocus(bool focus)
{
	BControl::MakeFocus(focus);
	Invalidate();
}


void
PageItem::SetValue(int32 value)
{
	if (value != Value())
		BControl::SetValue(value);
}


void
PageItem::DrawFocus(float radius)
{
	if (IsFocus())
		draw_ring(this, Bounds(), radius);
}


// #pragma mark - PersonRow


PersonRow::PersonRow(int look, const BString& name, const BString& note,
	BMessage* message)
	:
	PageItem("someone", message),
	fLook(look),
	fName(name),
	fNote(note)
{
	const float high = std::max(PortraitSide(),
		line_height(be_bold_font) + line_height(be_plain_font));
	SetExplicitSize(BSize(page_width(), high + roundf(8 * unit()) - 1));
}


PersonRow::~PersonRow()
{
}


float
PersonRow::PortraitSide() const
{
	return roundf(34 * unit());
}


void
PersonRow::SetPortrait(BBitmap* bitmap)
{
	fPortrait.reset(bitmap);
	Invalidate();
}


void
PersonRow::SetNote(const BString& note)
{
	if (note == fNote)
		return;
	fNote = note;
	Invalidate();
}


void
PersonRow::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	const bool on = Value() == B_CONTROL_ON;
	const rgb_color accent = panel_accent_color();
	const float radius = theme_corner_radius(B_THEME_CORNER_CONTROL) > 0
		? roundf(8 * unit()) : 0;
	if (on) {
		SetHighColor(accent);
		r5_fill_round_rect(this, bounds, radius, radius);
	}
	const float side = PortraitSide();
	const float edge = roundf(6 * unit());
	const float top = floorf((bounds.Height() + 1 - side) / 2);
	if (fPortrait != NULL) {
		float scale = 1;
		if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
			scale = 1;
		PushState();
		SetOrigin(edge, top);
		GlassTiles::draw_frame(this, fPortrait.get(), scale);
		PopState();
	} else {
		SetHighColor(150, 176, 200);
		FillRect(BRect(edge, top, edge + side - 1, top + side - 1));
	}
	SetDrawingMode(B_OP_OVER);
	const float left = edge + side + roundf(9 * unit());
	const float wide = bounds.right - edge - left;
	const float name = line_height(be_bold_font);
	float line = floorf((bounds.Height() + 1 - name
		- line_height(be_plain_font)) / 2);
	BString text(fName);
	be_bold_font->TruncateString(&text, B_TRUNCATE_END, wide);
	SetHighColor(on ? r5_label_color_on(accent) : panel_text_color());
	draw_lines(this, text, be_bold_font, left, line);
	text = fNote;
	be_plain_font->TruncateString(&text, B_TRUNCATE_END, wide);
	if (!on)
		SetHighColor(quiet_text_color());
	draw_lines(this, text, be_plain_font, left, line);
	SetDrawingMode(B_OP_COPY);
	DrawFocus(radius);
}


// #pragma mark - ChoiceRow


ChoiceRow::ChoiceRow(const BString& name, const BString& note,
	BMessage* message)
	:
	PageItem("choice", message),
	fName(name),
	fNote(note)
{
	SetExplicitSize(BSize(page_width(), line_height(be_bold_font)
		+ line_height(be_plain_font) + roundf(8 * unit()) - 1));
}


void
ChoiceRow::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	const bool on = Value() == B_CONTROL_ON;
	const rgb_color accent = panel_accent_color();
	const float radius = theme_corner_radius(B_THEME_CORNER_CONTROL) > 0
		? roundf(8 * unit()) : 0;
	if (on) {
		SetHighColor(accent);
		r5_fill_round_rect(this, bounds, radius, radius);
	}
	SetDrawingMode(B_OP_OVER);
	const float left = roundf(9 * unit());
	float line = roundf(4 * unit());
	const rgb_color plain = on ? r5_label_color_on(accent)
		: panel_text_color();
	SetHighColor(IsEnabled() ? plain : quiet_text_color());
	draw_lines(this, fName, be_bold_font, left, line);
	if (!on)
		SetHighColor(quiet_text_color());
	BString text(fNote);
	be_plain_font->TruncateString(&text, B_TRUNCATE_END,
		bounds.right - 2 * left);
	draw_lines(this, text, be_plain_font, left, line);
	SetDrawingMode(B_OP_COPY);
	DrawFocus(radius);
}


// #pragma mark - StyleTile


StyleTile::StyleTile(int look, BMessage* message)
	:
	PageItem("style", message),
	fLook(look)
{
	SetExplicitSize(TileSize());
}


StyleTile::~StyleTile()
{
}


float
StyleTile::Gap()
{
	return roundf(6 * unit());
}


// Three beside each other
BSize
StyleTile::TileSize()
{
	const float wide = floorf((page_width() + 1 - 2 * Gap()) / 3);
	return BSize(wide - 1, roundf(wide * 0.62f) - 1);
}


void
StyleTile::SetPicture(BBitmap* bitmap)
{
	fPicture.reset(bitmap);
	Invalidate();
}


void
StyleTile::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	if (fPicture != NULL) {
		float scale = 1;
		if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
			scale = 1;
		GlassTiles::draw_frame(this, fPicture.get(), scale);
	} else {
		SetHighColor(150, 176, 200);
		FillRect(bounds);
	}
	if (Value() == B_CONTROL_ON) {
		const int lines = (int)roundf(3 * unit());
		SetHighColor(panel_accent_color());
		for (int i = 0; i < lines; i++)
			StrokeRect(bounds.InsetByCopy(i, i));
	}
	DrawFocus(0);
}


// #pragma mark - StepView


StepView::StepView(const char* name, const char* text, int state)
	:
	BView("step", B_WILL_DRAW),
	fTitle(name),
	fText(wrapped_text(text, page_width() - roundf(26 * unit()))),
	fState(state)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetExplicitSize(BSize(page_width(), line_height(be_bold_font)
		+ lines_of(fText) * line_height(be_plain_font)
		+ roundf(8 * unit()) - 1));
}


void
StepView::Draw(BRect updateRect)
{
	const float side = roundf(16 * unit());
	float top = roundf(8 * unit());
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	SetHighColor(card_line_color());
	StrokeLine(BPoint(0, 0), BPoint(Bounds().right, 0));
	// The circle is round in every theme.
	const BRect ring(1, top + 1, side - 1, top + side - 1);
	if (fState > 0) {
		SetHighColor(good_color());
		r5_fill_ellipse(this, ring);
		SetHighColor(r5_label_color_on(good_color()));
		SetPenSize(1.8f * unit());
		SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		BShape check;
		check.MoveTo(BPoint(side * 0.29f, top + side * 0.52f));
		check.LineTo(BPoint(side * 0.45f, top + side * 0.68f));
		check.LineTo(BPoint(side * 0.73f, top + side * 0.35f));
		MovePenTo(B_ORIGIN);
		StrokeShape(&check);
	} else {
		SetHighColor(fState == 0 ? panel_accent_color()
			: quiet_text_color());
		SetPenSize(fState == 0 ? 2 : 1);
		StrokeEllipse(ring);
	}
	PopState();
	SetDrawingMode(B_OP_OVER);
	const float left = roundf(26 * unit());
	SetHighColor(panel_text_color());
	draw_lines(this, fTitle, be_bold_font, left, top);
	SetHighColor(quiet_text_color());
	draw_lines(this, fText, be_plain_font, left, top);
}


// #pragma mark - ReviewView


ReviewView::ReviewView(int stars, const char* text, const char* name)
	:
	BView("review", B_WILL_DRAW),
	fStars(stars),
	fText(wrapped_text(text, page_width())),
	fName(name)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetExplicitSize(BSize(page_width(), (lines_of(fText) + 2)
		* line_height(be_plain_font) + roundf(7 * unit()) - 1));
}


void
ReviewView::Draw(BRect updateRect)
{
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	SetHighColor(card_line_color());
	StrokeLine(BPoint(0, 0), BPoint(Bounds().right, 0));
	PopState();
	SetDrawingMode(B_OP_OVER);
	float top = roundf(7 * unit());
	SetHighColor(star_color());
	draw_lines(this, stars_text(fStars), be_plain_font, 0, top);
	SetHighColor(panel_text_color());
	draw_lines(this, fText, be_plain_font, 0, top);
	SetHighColor(quiet_text_color());
	draw_lines(this, fName, be_plain_font, 0, top);
}


// #pragma mark - TaskCard


TaskCard::TaskCard(const Task& task, BMessage* message)
	:
	PageItem("assignment", message),
	fTask(task),
	fScale(1)
{
	fWrapped = wrapped_text(_Text(), page_width() - roundf(57 * unit()));
	SetExplicitSize(BSize(page_width(), roundf(33 * unit())
		+ line_height(be_bold_font)
		+ (lines_of(fWrapped) + 1) * line_height(be_plain_font) - 1));
}


TaskCard::~TaskCard()
{
}


BString
TaskCard::_Text() const
{
	BString text(task_text(fTask));
	const BString part(task_part(fTask));
	if (!part.IsEmpty())
		text << " \xC2\xB7 " << part;
	return text;
}


void
TaskCard::SetTask(const Task& task)
{
	if (task.now == fTask.now && task.done == fTask.done)
		return;
	fTask = task;
	const int before = lines_of(fWrapped);
	fWrapped = wrapped_text(_Text(), page_width() - roundf(57 * unit()));
	if (lines_of(fWrapped) != before) {
		SetExplicitSize(BSize(page_width(), roundf(33 * unit())
			+ line_height(be_bold_font)
			+ (lines_of(fWrapped) + 1) * line_height(be_plain_font) - 1));
		Window()->PostMessage(kMsgPanelSized);
	}
	Invalidate();
}


void
TaskCard::AttachedToWindow()
{
	PageItem::AttachedToWindow();
	_MakePicture();
}


void
TaskCard::MessageReceived(BMessage* message)
{
	if (message->what == B_SCREEN_CHANGED)
		_MakePicture();
	PageItem::MessageReceived(message);
}


void
TaskCard::_MakePicture()
{
	if (r5_window_scale(Window(), &fScale) != B_OK || fScale <= 0)
		fScale = 1;
	fPicture.reset(icon_bitmap(task_icon(fTask.kind),
		roundf(24 * unit() * fScale)));
	Invalidate();
}


void
TaskCard::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	draw_card(this, bounds);
	const float edge = roundf(12 * unit());
	float top = roundf(9 * unit());
	if (fPicture != NULL) {
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		SetOrigin(edge, top + roundf(3 * unit()));
		GlassTiles::draw_frame(this, fPicture.get(), fScale);
		PopState();
	}
	SetDrawingMode(B_OP_OVER);
	const float left = edge + roundf(33 * unit());
	SetHighColor(panel_text_color());
	draw_lines(this, task_name(fTask.kind), be_bold_font, left, top);
	SetHighColor(quiet_text_color());
	draw_lines(this, fWrapped, be_plain_font, left, top);
	SetDrawingMode(B_OP_COPY);

	top += roundf(5 * unit());
	const float high = roundf(6 * unit());
	const bool isRound = theme_corner_radius(B_THEME_CORNER_CONTROL) > 0;
	const float corner = isRound ? high / 2 : 0;
	BRect bar(edge, top, bounds.right - edge, top + high - 1);
	rgb_color ground = panel_text_color();
	ground.alpha = 44;
	SetHighColor(ground);
	r5_fill_round_rect(this, bar, corner, corner);
	const float part = fTask.done ? 1 : std::max(0.0f, std::min(1.0f,
		fTask.now / (float)std::max(1, fTask.goal)));
	bar.right = roundf(bar.left + bar.Width() * part);
	if (part > 0 && bar.Width() >= 2 * corner) {
		SetHighColor(fTask.done ? good_color() : panel_accent_color());
		r5_fill_round_rect(this, bar, corner, corner);
	}

	top += high + roundf(4 * unit());
	SetDrawingMode(B_OP_OVER);
	float second = top;
	SetHighColor(quiet_text_color());
	draw_lines(this, fTask.done ? B_TRANSLATE("Done")
		: B_TRANSLATE("Reward"), be_plain_font, edge, top);
	const BString reward(task_reward(fTask));
	SetHighColor(panel_text_color());
	draw_lines(this, reward, be_bold_font,
		bounds.right - edge - ceilf(be_bold_font->StringWidth(reward)),
		second);
	SetDrawingMode(B_OP_COPY);

	const float radius = theme_corner_radius(
		BAppearanceKit::B_THEME_CORNER_PANEL) > 0 ? roundf(8 * unit()) : 0;
	if (Value() == B_CONTROL_ON) {
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		SetHighColor(panel_accent_color());
		SetPenSize(2);
		const BRect ring = bounds.InsetByCopy(1, 1);
		if (radius > 0)
			StrokeRoundRect(ring, radius, radius);
		else
			StrokeRect(ring);
		PopState();
	}
	DrawFocus(radius);
}
