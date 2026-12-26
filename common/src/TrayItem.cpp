/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The part of an app that sits in the Deskbar.
 */


#include "TrayItem.h"

#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <Window.h>

#include <algorithm>


static const uint32 kMsgTick = 'tray';


TrayItem::TrayItem(BRect frame, const char* name, const char* className,
	const char* signature, bigtime_t interval)
	:
	BView(frame, name, B_FOLLOW_LEFT | B_FOLLOW_TOP, B_WILL_DRAW),
	fClassName(className),
	fSignature(signature),
	fInterval(interval),
	fLook(r5_deskbar_tray_look()),
	fRunner(NULL)
{
}


TrayItem::TrayItem(BMessage* archive, const char* className,
	const char* signature, bigtime_t interval)
	:
	BView(archive),
	fClassName(className),
	fSignature(signature),
	fInterval(interval),
	fLook(r5_deskbar_tray_look()),
	fRunner(NULL)
{
}


TrayItem::~TrayItem()
{
	delete fRunner;
}


status_t
TrayItem::Archive(BMessage* archive, bool deep) const
{
	status_t status = BView::Archive(archive, deep);
	archive->RemoveName("class");
	if (status == B_OK)
		status = archive->AddString("class", fClassName);
	if (status == B_OK)
		status = archive->AddString("add_on", fSignature);
	return status;
}


void
TrayItem::AttachedToWindow()
{
	BView::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fLook = r5_deskbar_tray_look();
	SetToolTip(Name());
	const BMessage tick(kMsgTick);
	fRunner = new BMessageRunner(BMessenger(this), &tick, fInterval);
	Looper()->PostMessage(kMsgTick, this);
}


void
TrayItem::DetachedFromWindow()
{
	delete fRunner;
	fRunner = NULL;
	BView::DetachedFromWindow();
}


void
TrayItem::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	const float side = std::min(bounds.Width(), bounds.Height()) + 1;
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(fLook.style == R5_TRAY_STYLE_SYMBOLS
		? fLook.color : ui_color(B_PANEL_TEXT_COLOR));
	SetScale(side / 24);
	SetPenSize(2);
	SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	DrawSymbol();
	PopState();
}


void
TrayItem::MouseDown(BPoint where)
{
	int32 buttons = B_PRIMARY_MOUSE_BUTTON;
	if (Looper()->CurrentMessage() != NULL)
		Looper()->CurrentMessage()->FindInt32("buttons", &buttons);
	if ((buttons & B_PRIMARY_MOUSE_BUTTON) != 0)
		Clicked(where);
	else
		ShowMenu(where);
}


void
TrayItem::Clicked(BPoint where)
{
	ShowMenu(where);
}


void
TrayItem::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgTick:
			Tick();
			break;
		case R5_DESKBAR_TRAY_STYLE_CHANGED:
			if (r5_tray_look_update(&fLook, message))
				Invalidate();
			break;
		default:
			BView::MessageReceived(message);
			break;
	}
}


void
TrayItem::ShowMenu(BPoint where)
{
	BPopUpMenu* menu = new BPopUpMenu(Name(), false, false);
	menu->SetAsyncAutoDestruct(true);
	FillMenu(menu);
	menu->SetTargetForItems(this);
	menu->Go(ConvertToScreen(where), true, true, true);
}
