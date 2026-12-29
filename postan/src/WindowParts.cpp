/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Small parts of the windows of Postan.
 */


#include "WindowParts.h"

#include <Bitmap.h>
#include <Clipboard.h>
#include <LayoutUtils.h>
#include <Menu.h>
#include <StringView.h>
#include <Url.h>

#include <math.h>

#include <algorithm>

#include "AppParts.h"
#include "Checks.h"


IconMenuItem::IconMenuItem(const char* label, BMessage* message, icon_id icon,
	const char* hint, char shortcut)
	:
	BMenuItem(label, message, shortcut),
	fIcon(icon),
	fHint(hint)
{
}


IconMenuItem::IconMenuItem(BMenu* menu)
	:
	BMenuItem(menu),
	fIcon(ICON_NONE)
{
}


void
IconMenuItem::SetIcon(icon_id icon)
{
	fIcon = icon;
	fPicture = NULL;
	if (Menu() != NULL)
		Menu()->Invalidate();
}


void
IconMenuItem::SetPicture(const PictureRef& picture)
{
	fPicture = picture;
	if (Menu() != NULL)
		Menu()->Invalidate();
}


void
IconMenuItem::GetContentSize(float* _width, float* _height)
{
	BMenuItem::GetContentSize(_width, _height);
	if (_height != NULL)
		*_height = std::max(*_height, px(17));
	if (!fHint.IsEmpty()) {
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 11 / 12);
		if (_width != NULL)
			*_width = std::max(*_width, small.StringWidth(fHint));
		if (_height != NULL)
			*_height += px(15);
	}
	if (_width != NULL)
		*_width += px(24);
}


void
IconMenuItem::DrawContent()
{
	BMenu* const menu = Menu();
	const BPoint start = ContentLocation();
	const BBitmap* const bitmap = fPicture != NULL ? fPicture.get()
		: icon(fIcon, px(16), !IsEnabled());
	const drawing_mode mode = menu->DrawingMode();
	if (bitmap != NULL) {
		menu->SetDrawingMode(B_OP_ALPHA);
		menu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		const BPoint place(floorf(start.x), floorf(start.y));
		menu->DrawBitmap(bitmap, BRect(place, place + BPoint(px(16) - 1,
			px(16) - 1)));
	}
	menu->SetDrawingMode(B_OP_OVER);
	font_height height;
	menu->GetFontHeight(&height);
	const BPoint text(start.x + px(24), start.y + ceilf(height.ascent));
	menu->DrawString(Label(), text);
	if (!fHint.IsEmpty()) {
		menu->PushState();
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 11 / 12);
		menu->SetFont(&small);
		menu->SetHighColor(mix_color(menu->LowColor(), menu->HighColor(),
			190));
		menu->DrawString(fHint, text + BPoint(0, px(15)));
		menu->PopState();
	}
	menu->SetDrawingMode(mode);
}


// #pragma mark - IconMenuField


IconMenuField::IconMenuField(const char* name, const char* label,
	BMenu* menu)
	:
	BMenuField(name, label, new BMenu("")),
	fChoices(menu),
	fItem(new IconMenuItem(menu)),
	fUnused(MenuBar()->RemoveItem((int32)0))
{
	MenuBar()->AddItem(fItem);
}


IconMenuField::~IconMenuField()
{
	delete fUnused;
}


void
IconMenuField::Set(const char* label, icon_id icon, const PictureRef& picture)
{
	BString shown(label);
	be_plain_font->TruncateString(&shown, B_TRUNCATE_END, px(280));
	if (shown != fItem->Label()) {
		fItem->SetLabel(shown);
		InvalidateLayout();
	}
	fItem->SetIcon(icon);
	fItem->SetPicture(picture);
}


// #pragma mark - IconView


IconView::IconView(icon_id icon, float side)
	:
	BView("icon", B_WILL_DRAW | B_SUPPORTS_LAYOUT),
	fIcon(icon),
	fSide(side)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
IconView::SetIcon(icon_id icon)
{
	fIcon = icon;
	Invalidate();
}


void
IconView::Draw(BRect updateRect)
{
	const BBitmap* const bitmap = icon(fIcon, fSide);
	if (bitmap == NULL)
		return;
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	DrawBitmap(bitmap, B_ORIGIN);
}


BSize
IconView::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(fSide - 1, fSide - 1));
}


BSize
IconView::MaxSize()
{
	return MinSize();
}


BSize
IconView::PreferredSize()
{
	return MinSize();
}


// #pragma mark - LineView


LineView::LineView(orientation direction)
	:
	BView("line", B_WILL_DRAW | B_SUPPORTS_LAYOUT)
{
	SetExplicitSize(direction == B_VERTICAL ? BSize(0, B_SIZE_UNSET)
		: BSize(B_SIZE_UNSET, 0));
}


void
LineView::Draw(BRect updateRect)
{
	SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR),
		B_DARKEN_2_TINT));
	FillRect(updateRect);
}


// #pragma mark -


void
target_focus(BMenu* menu, BWindow* window)
{
	for (int32 i = 0; i < menu->CountItems(); i++) {
		if (menu->ItemAt(i)->Message() != NULL)
			menu->ItemAt(i)->SetTarget(NULL, window);
	}
}


void
show_view(BView* view, bool show)
{
	if (show == view->IsHidden(view)) {
		if (show)
			view->Show();
		else
			view->Hide();
	}
}


BStringView*
make_label(const char* name, const char* text)
{
	BStringView* const label = new BStringView(name, text);
	label->SetTruncation(B_TRUNCATE_END);
	label->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
	label->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	return label;
}


void
open_address(const BString& address)
{
	if (is_web_address(address))
		BUrl(address, false).OpenWithPreferredApplication(false);
}


void
copy_text(const BString& text)
{
	if (!be_clipboard->Lock())
		return;
	be_clipboard->Clear();
	be_clipboard->Data()->AddData("text/plain", B_MIME_TYPE, text.String(),
		text.Length());
	be_clipboard->Commit();
	be_clipboard->Unlock();
}
