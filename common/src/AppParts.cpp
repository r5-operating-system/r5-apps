/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Small things that the windows of several apps need.
 */


#include "AppParts.h"

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <Deskbar.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <Path.h>
#include <Roster.h>

#include <Card.h>
#include <ChromeView.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include <math.h>
#include <string.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "AppParts"


using namespace BAppearanceKit;


static const off_t kLargestFile = 256 * 1024 * 1024;


float
px(float value)
{
	return roundf(value * be_plain_font->Size() / 12);
}


rgb_color
quiet(color_which background, color_which text)
{
	return mix_color(ui_color(background), ui_color(text), 150);
}


void
warn(const char* text, status_t status)
{
	BString whole(text);
	if (status != B_OK)
		whole << "\n\n" << strerror(status);
	BAlert* alert = new BAlert(kAppName, whole, B_TRANSLATE("OK"), NULL,
		NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go(NULL);
}


// #pragma mark - files


BString
settings_file(const char* name)
{
	BPath path;
	BPath folder;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path, true) != B_OK
		|| path.Append(name) != B_OK || path.GetParent(&folder) != B_OK
		|| create_directory(folder.Path(), 0700) != B_OK) {
		return "";
	}
	return path.Path();
}


status_t
read_message(const BString& path, BMessage* message)
{
	BFile file(path, B_READ_ONLY);
	status_t status = file.InitCheck();
	off_t size = 0;
	if (status == B_OK)
		status = file.GetSize(&size);
	if (status == B_OK && size > kLargestFile)
		status = B_BAD_DATA;
	return status == B_OK ? message->Unflatten(&file) : status;
}


status_t
write_message(const BString& path, const BMessage& message)
{
	BMallocIO flat;
	const status_t status = message.Flatten(&flat);
	return status == B_OK
		? r5_replace_file(path, flat.Buffer(), flat.BufferLength()) : status;
}


void
keep_damaged_file(const BString& path)
{
	BString damaged(path);
	damaged << ".damaged";
	BEntry(path).Rename(damaged, true);
}


// #pragma mark - windows


// Like set_chrome_glass(), which also takes the color from behind what is on a
// card, so that the glass shows through it.
static void
set_glass(BView* view)
{
	if (dynamic_cast<BCard*>(view) != NULL)
		return;
	if (view->ViewColor() == B_TRANSPARENT_COLOR)
		view->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	set_view_glass(view, true);
	for (int32 i = 0; BView* const child = view->ChildAt(i); i++)
		set_glass(child);
}


void
show_glass(BWindow* window, BView* const* parts, int32 count)
{
	if (!window->Lock())
		return;
	set_window_glass(window, true);
	for (int32 i = 0; i < count; i++)
		set_glass(parts[i]);
	window->Unlock();
}


BBitmap*
draw_bitmap(float side, const std::function<void(BView*)>& draw)
{
	const BRect frame(0, 0, side - 1, side - 1);
	BBitmap* const bitmap = new BBitmap(frame, B_RGBA32, true);
	BView* const view = new BView(frame, NULL, B_FOLLOW_NONE, B_WILL_DRAW);
	bitmap->AddChild(view);
	if (bitmap->Lock()) {
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(0, 0, 0, 0);
		view->FillRect(frame);
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		draw(view);
		view->Sync();
		bitmap->Unlock();
	}
	return bitmap;
}


void
set_symbol(BToolButton* button, int32 glyph)
{
	BBitmap* const symbol = r5_glyph_bitmap((r5_glyph)glyph, px(16),
		ui_color(B_PANEL_TEXT_COLOR));
	button->SetIcon(symbol, B_CREATE_DISABLED_ICON_BITMAPS);
	delete symbol;
}


void
show_in_deskbar(const char* name, const char* file, bool show)
{
	BDeskbar deskbar;
	if (deskbar.HasItem(name) == show)
		return;
	if (!show) {
		deskbar.RemoveItem(name);
		return;
	}
	app_info info;
	BPath path;
	entry_ref ref;
	if (be_app->GetAppInfo(&info) == B_OK && path.SetTo(&info.ref) == B_OK
		&& path.GetParent(&path) == B_OK && path.Append(file) == B_OK
		&& get_ref_for_path(path.Path(), &ref) == B_OK) {
		deskbar.AddItem(&ref);
	}
}


// #pragma mark - GlassSlider


GlassSlider::GlassSlider(const char* name, BMessage* message, int32 lowest,
	int32 highest)
	:
	BSlider(name, NULL, message, lowest, highest, B_HORIZONTAL)
{
}


void
GlassSlider::Draw(BRect updateRect)
{
	DrawSlider();
}


// #pragma mark - SideWindow


SideWindow::SideWindow(BWindow* main, const char* title)
	:
	BWindow(BRect(0, 0, 10, 10), title, B_TITLED_WINDOW_LOOK,
		B_FLOATING_SUBSET_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fMain(main),
	fMainFrame(main->Frame())
{
	AddToSubset(main);
	fContent = new BChromeView("content", B_VERTICAL);
	fContent->GroupLayout()->SetSpacing(be_control_look->DefaultItemSpacing());
	fContent->GroupLayout()->SetInsets(B_USE_WINDOW_INSETS);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0).Add(fContent);
}


void
SideWindow::Place()
{
	ResizeToPreferred();
	CenterIn(fMainFrame);
	MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
}


void
SideWindow::Show()
{
	BWindow::Show();
	BView* const parts[] = { fContent };
	show_glass(this, parts, 1);
}


void
SideWindow::Tell(BMessage& message)
{
	fMain.SendMessage(&message);
}
