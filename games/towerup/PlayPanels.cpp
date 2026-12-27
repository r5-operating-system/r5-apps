/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "PlayPanels.h"

#include <GradientLinear.h>
#include <Button.h>
#include <Catalog.h>
#include <SpaceLayoutItem.h>

#include <algorithm>
#include <math.h>

#include <AccentButton.h>
#include <R5UI.h>
#include <Themes.h>

#include "PageViews.h"
#include "Panel.h"
#include "PlayTexts.h"
#include "Texts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PlayPanels"


using BAppearanceKit::BAccentButton;


static float
unit()
{
	return be_plain_font->Size() / 12;
}


static float
line_height(const BFont* font)
{
	font_height height;
	font->GetHeight(&height);
	return ceilf(height.ascent + height.descent);
}


// #pragma mark - KeyBar


NameTab::NameTab()
	:
	BView("name", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fMost(400)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


void
NameTab::SetName(const char* name)
{
	if (fName == name)
		return;
	fName = name;
	InvalidateLayout();
	Invalidate();
}


void
NameTab::SetMost(float width)
{
	if (width == fMost)
		return;
	fMost = width;
	InvalidateLayout();
}


BSize
NameTab::MinSize()
{
	const float box = roundf(12 * unit());
	return BSize(std::min(fMost, ceilf(be_bold_font->StringWidth(fName))
		+ box + 3 * roundf(12 * unit())), roundf(30 * unit()) - 1);
}


BSize
NameTab::MaxSize()
{
	return MinSize();
}


BSize
NameTab::PreferredSize()
{
	return MinSize();
}


void
NameTab::MessageReceived(BMessage* message)
{
	BView::MessageReceived(message);
	if (message->what == B_FONTS_UPDATED)
		InvalidateLayout();
	if (message->what == B_FONTS_UPDATED
		|| message->what == B_COLORS_UPDATED) {
		Invalidate();
	}
}


void
NameTab::Draw(BRect updateRect)
{
	const bool plain = has_high_contrast();
	const rgb_color face = plain ? make_color(0, 0, 0)
		: ui_color(B_WINDOW_TAB_COLOR);
	const rgb_color ink = plain ? panel_text_color()
		: ui_color(B_WINDOW_TEXT_COLOR);
	const rgb_color line = plain ? panel_text_color()
		: tint_color(face, B_DARKEN_2_TINT);
	const BRect bounds = Bounds();
	const auto fill = [&](BRect frame) {
		if (plain) {
			SetHighColor(face);
			FillRect(frame);
			return;
		}
		BGradientLinear gradient(frame.LeftTop(), frame.LeftBottom());
		gradient.AddColor(tint_color(face, 0.6f), 0);
		gradient.AddColor(face, 255);
		FillRect(frame, gradient);
	};
	fill(bounds);
	SetHighColor(line);
	StrokeRect(bounds);
	const float edge = roundf(12 * unit());
	const float side = roundf(12 * unit());
	const float top = roundf((bounds.Height() + 1 - side) / 2);
	const BRect box(edge, top, edge + side - 1, top + side - 1);
	fill(box);
	SetHighColor(line);
	StrokeRect(box);
	SetFont(be_bold_font);
	font_height height;
	GetFontHeight(&height);
	BString name(fName);
	const float left = box.right + 1 + edge;
	TruncateString(&name, B_TRUNCATE_END, bounds.right - edge / 2 - left);
	SetHighColor(ink);
	SetDrawingMode(B_OP_OVER);
	DrawString(name, BPoint(left, roundf((bounds.Height() + 1
		+ height.ascent - height.descent) / 2)));
	SetDrawingMode(B_OP_COPY);
}


KeyBar::KeyBar()
	:
	BView("keys", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
KeyBar::Set(bool sideways, bool upward, const char* enter)
{
	std::vector<Key> keys;
	if (sideways) {
		keys.push_back({ "\xE2\x86\x90 \xE2\x86\x92",
			B_TRANSLATE_COMMENT("Move", "left or right, before building") });
	}
	if (upward) {
		keys.push_back({ "\xE2\x86\x91 \xE2\x86\x93",
			B_TRANSLATE_COMMENT("Floor", "a key goes up or down") });
	}
	keys.push_back({ B_TRANSLATE_COMMENT("Enter", "the key"), enter });
	keys.push_back({ B_TRANSLATE_COMMENT("Esc", "the key"),
		B_TRANSLATE_COMMENT("Stop", "a key") });
	bool same = keys.size() == fKeys.size();
	for (size_t i = 0; same && i < keys.size(); i++)
		same = keys[i].cap == fKeys[i].cap && keys[i].text == fKeys[i].text;
	if (same)
		return;
	fKeys = keys;
	InvalidateLayout();
	Invalidate();
}


float
KeyBar::_CapWidth(const Key& key) const
{
	return ceilf(be_bold_font->StringWidth(key.cap)) + roundf(16 * unit());
}


BSize
KeyBar::MinSize()
{
	float width = 0;
	for (const Key& key : fKeys) {
		width += _CapWidth(key) + roundf(7 * unit())
			+ ceilf(be_plain_font->StringWidth(key.text))
			+ (width > 0 ? roundf(16 * unit()) : 0);
	}
	return BSize(width, line_height(be_bold_font) + roundf(6 * unit()) - 1);
}


BSize
KeyBar::MaxSize()
{
	return MinSize();
}


BSize
KeyBar::PreferredSize()
{
	return MinSize();
}


void
KeyBar::Draw(BRect updateRect)
{
	const float high = Bounds().Height();
	const float radius = BAppearanceKit::theme_corner_radius(
		BAppearanceKit::B_THEME_CORNER_CONTROL) > 0 ? roundf(5 * unit()) : 0;
	font_height height;
	be_plain_font->GetHeight(&height);
	const float base = roundf((high + 1 + height.ascent - height.descent)
		/ 2);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	float x = 0;
	for (const Key& key : fKeys) {
		BRect cap(x, 0, x + _CapWidth(key) - 1, high);
		SetHighColor(card_face_color());
		r5_fill_round_rect(this, cap, radius, radius);
		SetHighColor(has_high_contrast() ? panel_text_color()
			: quiet_text_color());
		for (int line = 0; line < (has_high_contrast() ? 2 : 1); line++) {
			if (radius > 0)
				StrokeRoundRect(cap, radius, radius);
			else
				StrokeRect(cap);
			cap.InsetBy(1, 1);
		}
		SetHighColor(panel_text_color());
		SetFont(be_bold_font);
		DrawString(key.cap, BPoint(x + roundf(8 * unit()), base));
		x += _CapWidth(key) + roundf(7 * unit());
		SetFont(be_plain_font);
		DrawString(key.text, BPoint(x, base));
		x += ceilf(be_plain_font->StringWidth(key.text))
			+ roundf(16 * unit());
	}
	SetDrawingMode(B_OP_COPY);
}


// #pragma mark - GuideView


// How far the explanation is
class StepBar : public BView {
public:
	StepBar()
		:
		BView("bar", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fPart(0)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	void SetPart(float part)
	{
		fPart = part;
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		BRect bar = Bounds();
		const float radius = floorf((bar.Height() + 1) / 2);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		rgb_color back = panel_text_color();
		back.alpha = has_high_contrast() ? 90 : 40;
		SetHighColor(back);
		r5_fill_round_rect(this, bar, radius, radius);
		SetHighColor(panel_accent_color());
		bar.right = roundf((bar.Width() + 1) * fPart) - 1;
		r5_fill_round_rect(this, bar, radius, radius);
		SetDrawingMode(B_OP_COPY);
	}

private:
	float	fPart;
};


// Stars in a row, in the middle
class StarRow : public BView {
public:
	StarRow()
		:
		BView("stars", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	virtual void Draw(BRect updateRect)
	{
		BFont font(be_plain_font);
		font.SetSize(roundf(22 * unit()));
		SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		SetDrawingMode(B_OP_OVER);
		SetHighColor(star_color());
		const char* const stars = "\xE2\x98\x85\xE2\x98\x85\xE2\x98\x85"
			"\xE2\x98\x85\xE2\x98\x85";
		DrawString(stars, BPoint(roundf((Bounds().Width() + 1
				- font.StringWidth(stars)) / 2),
			roundf((Bounds().Height() + 1 + height.ascent - height.descent)
				/ 2)));
		SetDrawingMode(B_OP_COPY);
	}
};


GuideView::GuideView()
	:
	BGroupView(B_VERTICAL, 0),
	fStep(0)
{
	fTitle = new GlassLabel("");
	fTitle->SetFont(be_bold_font);
	fCount = new GlassLabel("", true);
	fText = new GlassLabel("");
	fBar = new StepBar();
	fStop = new BButton("stop", B_TRANSLATE("Stop the tour"),
		new BMessage(kMsgGuideStop));
	fSkip = new BButton("skip", B_TRANSLATE("Skip"),
		new BMessage(kMsgGuideSkip));
	BGroupView* const head = new BGroupView(B_HORIZONTAL, 8);
	head->GroupLayout()->AddView(fTitle);
	head->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	head->GroupLayout()->AddView(fCount);
	BGroupView* const buttons = new BGroupView(B_HORIZONTAL, 8);
	buttons->GroupLayout()->AddView(fStop);
	buttons->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	buttons->GroupLayout()->AddView(fSkip);
	for (BView* const view : { (BView*)head, (BView*)fText, fBar,
			(BView*)buttons }) {
		GroupLayout()->AddView(view);
	}
}


void
GuideView::SetSizes()
{
	GroupLayout()->SetSpacing(roundf(8 * unit()));
	fBar->SetExplicitSize(BSize(roundf(262 * unit()),
		roundf(7 * unit()) - 1));
	const int step = fStep;
	fStep = 0;
	SetStep(step);
}


void
GuideView::SetStep(int step)
{
	if (step == fStep || step <= 0)
		return;
	fStep = step;
	fTitle->SetText(guide_name(step));
	BString count(B_TRANSLATE("%step% of %steps%"));
	count.ReplaceFirst("%step%", number_text(step));
	count.ReplaceFirst("%steps%", number_text(kGuideSteps));
	fCount->SetText(count);
	fText->SetText(wrapped_text(guide_text(step), 262 * unit()));
	static_cast<StepBar*>(fBar)->SetPart(step / (float)kGuideSteps);
	const bool last = step == kGuideSteps;
	fSkip->SetLabel(last ? B_TRANSLATE("Done") : B_TRANSLATE("Skip"));
	if (last && !fStop->IsHidden(fStop))
		fStop->Hide();
	else if (!last && fStop->IsHidden(fStop))
		fStop->Show();
}


// #pragma mark - FeastView


FeastView::FeastView()
	:
	BGroupView(B_VERTICAL, 0)
{
	fStars = new StarRow();
	fTitle = new GlassLabel("");
	fText = new GlassLabel("", true);
	fTitle->SetAlignment(B_ALIGN_CENTER);
	fText->SetAlignment(B_ALIGN_CENTER);
	fPicture = new BButton("picture", B_TRANSLATE("Take a picture"),
		new BMessage(kMsgFeastPhoto));
	fGo = new BAccentButton("go", B_TRANSLATE("Keep building"),
		new BMessage(kMsgFeastGo));
	BGroupView* const buttons = new BGroupView(B_HORIZONTAL, 8);
	buttons->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	buttons->GroupLayout()->AddView(fPicture);
	buttons->GroupLayout()->AddView(fGo);
	buttons->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	for (BView* const view : { fStars, (BView*)fTitle, (BView*)fText,
			(BView*)buttons }) {
		GroupLayout()->AddView(view);
	}
}


void
FeastView::SetSizes()
{
	GroupLayout()->SetSpacing(roundf(6 * unit()));
	BFont large(be_bold_font);
	large.SetSize(roundf(19 * unit()));
	fTitle->SetFont(&large);
	const float wide = roundf(434 * unit());
	fStars->SetExplicitSize(BSize(wide, roundf(26 * unit())));
	fTitle->SetTruncation(B_TRUNCATE_END);
	fTitle->SetExplicitMinSize(BSize(wide, B_SIZE_UNSET));
	fTitle->SetExplicitPreferredSize(BSize(wide, B_SIZE_UNSET));
	fTitle->SetExplicitMaxSize(BSize(wide, B_SIZE_UNSET));
	// The blue button is as high as the plain one beside it.
	fGo->SetExplicitSize(BSize(B_SIZE_UNSET,
		fPicture->PreferredSize().height));
}


void
FeastView::Set(const BString& tower, int people)
{
	BString text(B_TRANSLATE("%tower% is a true Tower"));
	text.ReplaceFirst("%tower%", tower);
	fTitle->SetText(text);
	text = B_TRANSLATE("%number% people in the tower. Party tonight!");
	text.ReplaceFirst("%number%", number_text(people));
	fText->SetText(wrapped_text(text, 434 * unit()));
}
