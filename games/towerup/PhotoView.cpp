/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The panel in which the player takes a picture of the tower.
 */


#include "PhotoView.h"

#include <Bitmap.h>
#include <BitmapStream.h>
#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <Looper.h>
#include <NodeInfo.h>
#include <Path.h>
#include <SpaceLayoutItem.h>
#include <TranslationDefs.h>
#include <TranslatorFormats.h>
#include <TranslatorRoster.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <memory>

#include <AccentButton.h>
#include <ChromeView.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <SegmentedControl.h>
#include <ToolButton.h>

#include "GlassTiles.h"
#include "Panel.h"
#include "Photo.h"
#include "Texts.h"
#include "TowerView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PhotoView"


using BAppearanceKit::BAccentButton;


enum {
	kMsgMake = 'phmk',
	kMsgMade = 'phmd',
	kMsgChanged = 'phch'
};

static const float kPreviewWidth = 568;		// with a font of 12
static const float kPreviewHeight = 300;
static const int kLargeWidth = 2272;		// four times as large
static const int kLargeHeight = 1200;


// #pragma mark - PhotoMaker


// Draws the pictures, so that no window has to wait for them
class PhotoMaker : public BLooper {
public:
	PhotoMaker(TowerView* tower)
		:
		BLooper("tower photo"),
		fTower(tower),
		fNewest(0)
	{
	}

	// From another thread: previews before this one are not wanted.
	void SetNewest(int32 number) { atomic_set(&fNewest, number); }

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what != kMsgMake) {
			BLooper::MessageReceived(message);
			return;
		}
		BMessenger target;
		message->FindMessenger("target", &target);
		const int32 number = message->GetInt32("number", 0);
		entry_ref folder;
		const bool saves = message->FindRef("directory", &folder) == B_OK;
		if (!saves && number != atomic_get(&fNewest))
			return;
		std::unique_ptr<BBitmap> bitmap(_Make(*message));
		if (!saves) {
			if (bitmap == NULL)
				return;
			BMessage made(kMsgMade);
			made.AddInt32("number", number);
			made.AddPointer("bitmap", bitmap.get());
			if (target.SendMessage(&made) == B_OK) {
				// The window that gets the message deletes it.
				// cppcheck-suppress ignoredReturnValue
				bitmap.release();
			}
			return;
		}
		BMessage done(kMsgPhotoSaved);
		done.AddInt32("status", bitmap == NULL ? B_NO_MEMORY
			: _Write(bitmap.release(), folder,
				message->GetString("name", "TowerUp.png")));
		target.SendMessage(&done);
	}

private:
	BBitmap* _Make(const BMessage& message)
	{
		const int width = message.GetInt32("width", 0);
		const int height = message.GetInt32("height", 0);
		if (fTower->Pictures() == NULL || width <= 0 || height <= 0)
			return NULL;
		const BSize seen = fTower->PixelSize();
		const View looks = fTower->Looks();
		fTower->LockWorld();
		std::unique_ptr<World> world(new World(fTower->TheWorld()));
		fTower->UnlockWorld();
		const View view = photo_view(*world, message.GetBool("whole", true),
			looks, (int)seen.width, (int)seen.height, width, height);
		std::vector<uint32_t> pixels;
		draw_photo(*world, *fTower->Pictures(), view,
			(PhotoLight)message.GetInt32("light", kPhotoNow), width, height,
			pixels);

		std::unique_ptr<BBitmap> bitmap(new BBitmap(BRect(0, 0, width - 1,
			height - 1), B_BITMAP_ACCEPTS_VIEWS, B_RGB32));
		if (bitmap->InitCheck() != B_OK)
			return NULL;
		for (int y = 0; y < height; y++) {
			memcpy((uint8*)bitmap->Bits() + y * bitmap->BytesPerRow(),
				&pixels[(size_t)y * width], width * 4);
		}
		if (message.GetBool("named", true)) {
			_DrawName(*bitmap, message.GetString("tower", ""),
				day_text(*world));
		}
		return bitmap.release();
	}

	// On a strip along the lower edge
	static void _DrawName(BBitmap& bitmap, const char* name,
		const BString& day)
	{
		const BRect bounds = bitmap.Bounds();
		BView* const view = new BView(bounds, "name", B_FOLLOW_NONE, 0);
		if (!bitmap.Lock()) {
			delete view;
			return;
		}
		bitmap.AddChild(view);
		const float unit = (bounds.Height() + 1) / 300;
		BRect strip(bounds);
		strip.top = bounds.bottom + 1 - roundf(30 * unit);
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetHighColor(16, 20, 30, 190);
		view->FillRect(strip);
		view->SetDrawingMode(B_OP_OVER);
		BFont bold(be_bold_font);
		bold.SetSize(roundf(14 * unit));
		BFont plain(be_plain_font);
		plain.SetSize(roundf(12 * unit));
		const float edge = roundf(12 * unit);
		const float line = bounds.bottom + 1 - roundf(10.5f * unit);
		view->SetFont(&plain);
		const float wide = view->StringWidth(day);
		view->SetHighColor(214, 220, 230);
		view->DrawString(day, BPoint(bounds.right - edge - wide, line));
		view->SetFont(&bold);
		view->SetHighColor(255, 255, 255);
		BString text(name);
		view->TruncateString(&text, B_TRUNCATE_END,
			bounds.Width() - wide - 3 * edge);
		view->DrawString(text, BPoint(edge, line));
		view->Sync();
		view->RemoveSelf();
		bitmap.Unlock();
		delete view;
	}

	// Takes the bitmap. A file that was there stays when this one cannot be
	// made.
	static status_t _Write(BBitmap* bitmap, const entry_ref& folder,
		const char* name)
	{
		BBitmapStream stream(bitmap);
		BMallocIO data;
		BTranslatorRoster* const roster = BTranslatorRoster::Default();
		status_t status = roster == NULL ? B_NO_TRANSLATOR
			: roster->Translate(&stream, NULL, NULL, &data, B_PNG_FORMAT);
		if (status != B_OK)
			return status;
		const BDirectory directory(&folder);
		BFile file;
		status = file.SetTo(&directory, name,
			B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
		if (status != B_OK)
			return status;
		status = file.WriteExactly(data.Buffer(), data.BufferLength());
		if (status == B_OK)
			BNodeInfo(&file).SetType("image/png");
		return status;
	}

	TowerView*		fTower;
	int32			fNewest;
};


// #pragma mark - PhotoPreview


class PhotoPreview : public BView {
public:
	PhotoPreview()
		:
		BView("preview", B_WILL_DRAW)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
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


// #pragma mark - PhotoView


static BGroupView*
make_choice(const char* title, PanelChoice* choice)
{
	BGroupView* const group = new BGroupView(B_VERTICAL, 6);
	GlassLabel* const label = new GlassLabel(title);
	label->SetFont(be_bold_font);
	group->GroupLayout()->AddView(label);
	choice->SetEqualWidths(true);
	choice->SetAccentChosen(true);
	group->GroupLayout()->AddView(choice);
	return group;
}


PhotoView::PhotoView(TowerView* tower)
	:
	BGroupView(B_VERTICAL, 12),
	fMaker(new PhotoMaker(tower)),
	fAsked(0)
{
	fMaker->Run();

	BGroupView* const head = new BGroupView(B_HORIZONTAL, 4);
	GlassLabel* const title = new GlassLabel(
		B_TRANSLATE("Picture of the tower"));
	title->SetFont(be_bold_font);
	PanelToolButton* const close = new PanelToolButton("close", R5_GLYPH_CROSS,
		new BMessage(kMsgPhotoClose));
	close->SetToolTip(B_TRANSLATE("Close"));
	head->GroupLayout()->AddView(title);
	head->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	head->GroupLayout()->AddView(close);

	fPreview = new PhotoPreview();
	fWhole = new PanelChoice("whole", new BMessage(kMsgChanged));
	fWhole->AddSegment(B_TRANSLATE("Whole tower"));
	fWhole->AddSegment(B_TRANSLATE("What I see"));
	fLight = new PanelChoice("light", new BMessage(kMsgChanged));
	fLight->AddSegment(B_TRANSLATE("Now"));
	fLight->AddSegment(B_TRANSLATE_COMMENT("Day", "the light of day"));
	fLight->AddSegment(B_TRANSLATE("Evening"));
	BGroupView* const choices = new BGroupView(B_HORIZONTAL, 16);
	choices->GroupLayout()->AddView(make_choice(
		B_TRANSLATE("In the picture"), fWhole), 1);
	choices->GroupLayout()->AddView(make_choice(B_TRANSLATE("Light"),
		fLight), 1);

	fNamed = new BCheckBox("named", B_TRANSLATE("Name and year below it"),
		new BMessage(kMsgChanged));
	fNamed->SetValue(B_CONTROL_ON);
	fCancel = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(kMsgPhotoClose));
	fSave = new BAccentButton("save", B_TRANSLATE("Save" B_UTF8_ELLIPSIS),
		new BMessage(kMsgPhotoSave));
	BGroupView* const row = new BGroupView(B_HORIZONTAL, 8);
	row->GroupLayout()->AddView(fNamed);
	row->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	row->GroupLayout()->AddView(fCancel);
	row->GroupLayout()->AddView(fSave);

	for (BView* const view : { (BView*)head, (BView*)fPreview,
			(BView*)choices, (BView*)row }) {
		GroupLayout()->AddView(view);
	}
	SetSizes();
}


PhotoView::~PhotoView()
{
	if (fMaker->Lock())
		fMaker->Quit();
}


void
PhotoView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	for (BControl* const control : { (BControl*)fWhole, (BControl*)fLight,
			(BControl*)fNamed }) {
		control->SetTarget(this);
	}
	SetSizes();
}


void
PhotoView::SetSizes()
{
	const float unit = be_plain_font->Size() / 12;
	// Beside each other below the picture
	for (PanelChoice* const choice : { fWhole, fLight })
		choice->SetLeast(floorf((roundf(kPreviewWidth * unit) - 16) / 2) - 1);
	fPreview->SetExplicitSize(BSize(roundf(kPreviewWidth * unit) - 1,
		roundf(kPreviewHeight * unit) - 1));
	// The blue button is as high and as wide as the plain one beside it.
	for (BButton* const button : { fCancel, (BButton*)fSave })
		button->SetExplicitSize(BSize(B_SIZE_UNSET, B_SIZE_UNSET));
	const float wide = std::max(roundf(100 * unit), std::max(
		fCancel->PreferredSize().width, fSave->PreferredSize().width));
	const BSize size(wide, fCancel->PreferredSize().height);
	for (BButton* const button : { fCancel, (BButton*)fSave })
		button->SetExplicitSize(size);
}


void
PhotoView::Start(const BString& name)
{
	fName = name;
	fPreview->SetBitmap(NULL);
	_Ask();
}


void
PhotoView::Stop()
{
	fMaker->SetNewest(++fAsked);
	fPreview->SetBitmap(NULL);
}


void
PhotoView::_Fill(BMessage& message) const
{
	message.AddBool("whole", fWhole->Value() == 0);
	message.AddInt32("light", kPhotoNow + fLight->Value());
	message.AddBool("named", fNamed->Value() == B_CONTROL_ON);
	message.AddString("tower", fName);
}


void
PhotoView::_Ask()
{
	float scale = 1;
	if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
		scale = 1;
	const float unit = be_plain_font->Size() / 12;
	BMessage message(kMsgMake);
	_Fill(message);
	message.AddInt32("number", ++fAsked);
	message.AddInt32("width", (int32)floorf(roundf(kPreviewWidth * unit)
		* scale));
	message.AddInt32("height", (int32)floorf(roundf(kPreviewHeight * unit)
		* scale));
	message.AddMessenger("target", BMessenger(this));
	fMaker->SetNewest(fAsked);
	fMaker->PostMessage(&message);
}


void
PhotoView::Save(const BMessage& where, const BMessenger& target)
{
	entry_ref folder;
	if (where.FindRef("directory", &folder) != B_OK)
		return;
	BString name(where.GetString("name", "TowerUp"));
	if (!name.IEndsWith(".png"))
		name << ".png";
	BMessage message(kMsgMake);
	_Fill(message);
	message.AddInt32("width", kLargeWidth);
	message.AddInt32("height", kLargeHeight);
	message.AddRef("directory", &folder);
	message.AddString("name", name);
	message.AddMessenger("target", target);
	fMaker->PostMessage(&message);
}


void
PhotoView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgMade:
		{
			void* bitmap = NULL;
			if (message->FindPointer("bitmap", &bitmap) != B_OK)
				break;
			if (message->GetInt32("number", 0) == fAsked)
				fPreview->SetBitmap((BBitmap*)bitmap);
			else
				delete (BBitmap*)bitmap;
			break;
		}

		case kMsgChanged:
			_Ask();
			break;

		case B_FONTS_UPDATED:
			BGroupView::MessageReceived(message);
			SetSizes();
			break;

		default:
			BGroupView::MessageReceived(message);
			break;
	}
}
