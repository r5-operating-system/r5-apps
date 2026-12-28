/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The help of a game.
 */


#include "HelpWindow.h"

#include <Button.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <Screen.h>
#include <ScrollBar.h>
#include <StringView.h>
#include <TextView.h>

#include <algorithm>
#include <math.h>

#include <OverlayScrollView.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "HelpWindow"


static BTextView*
make_text(const char* text, float width)
{
	BTextView* view = new BTextView("text");
	view->MakeEditable(false);
	view->MakeSelectable(false);
	view->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	view->SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	const rgb_color ink = ui_color(B_PANEL_TEXT_COLOR);
	view->SetFontAndColor(be_plain_font, B_FONT_ALL, &ink);
	view->SetText(text);
	view->SetExplicitSize(BSize(width, B_SIZE_UNSET));
	return view;
}


HelpWindow::HelpWindow(BRect game, const HelpText* texts, size_t count,
	BWindow* owner)
	:
	BWindow(BRect(0, 0, 10, 10), B_TRANSLATE("Help"), B_TITLED_WINDOW,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_CLOSE_ON_ESCAPE)
{
	if (owner != NULL) {
		SetFeel(B_FLOATING_SUBSET_WINDOW_FEEL);
		AddToSubset(owner);
	}
	const float width = roundf(be_plain_font->Size() * 34);
	BButton* close = new BButton("ok", B_TRANSLATE("OK"),
		new BMessage(B_QUIT_REQUESTED));
	// The texts scroll when they are higher than the screen; the button stays.
	BGroupView* const page = new BGroupView(B_VERTICAL);
	fPage = page;
	BLayoutBuilder::Group<> inside(page);
	for (size_t i = 0; i < count; i++) {
		BStringView* title = new BStringView("title", texts[i].title);
		title->SetFont(be_bold_font);
		fParts.push_back(title);
		inside.AddGroup(B_VERTICAL, 0)
			.Add(title)
			.Add(make_text(texts[i].text, width))
			.End();
	}
	BScrollView* const scroll = new BAppearanceKit::BOverlayScrollView("scroll",
		page, 0, false, true, B_NO_BORDER);
	// The height follows the wrapped text, which the smallest size of the
	// layout does not know (as in BFirstStartWindow::FitHeight()).
	BLayout* const layout = page->GetLayout();
	float height = layout->PreferredSize().height;
	if (layout->HasHeightForWidth()) {
		float minimum;
		float maximum;
		layout->GetHeightForWidth(width, &minimum, &maximum, &height);
	}
	const BRect screen = BScreen(owner).Frame();
	// With room for the tab, the button and a part of what is behind it
	const float around = close->PreferredSize().height
		+ 4 * be_control_look->DefaultItemSpacing();
	const float most = screen.Height() - around - 80;
	const bool scrolls = height > most;
	const float bar = scrolls ? roundf(be_plain_font->Size()) : 0;
	page->GroupLayout()->SetInsets(0, 0, bar, 0);
	page->SetExplicitPreferredSize(BSize(width + bar, height));
	// Once, before the window measures it: a BScrollView does not tell the
	// layout around it about a second size.
	scroll->SetExplicitSize(BSize(width + bar, std::min(height, most)));
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(scroll)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(close)
		.End();
	SetDefaultButton(close);
	ResizeTo(GetLayout()->PreferredSize().width,
		GetLayout()->PreferredSize().height);
	CenterIn(game);
	MoveOnScreen();
}


void
HelpWindow::ShowPart(size_t part)
{
	if (part >= fParts.size())
		return;
	Layout(true);
	BRect title = fParts[part]->Bounds();
	fParts[part]->ConvertToScreen(&title);
	fPage->ConvertFromScreen(&title);
	BScrollBar* const bar = fPage->ScrollBar(B_VERTICAL);
	if (bar != NULL)
		bar->SetValue(title.top);
}
