/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of PecoBeat.
 */


#include "BeatWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Catalog.h>
#include <Entry.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <SoundPlayer.h>
#include <StringView.h>

#include <ChromeView.h>
#include <OverlayScrollView.h>
#include <R5Icons.h>
#include <R5Storage.h>
#include <R5UI.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include <math.h>
#include <stdlib.h>

#include <algorithm>

#include "AppParts.h"
#include "BeatViews.h"
#include "HaikuIcons.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BeatWindow"


using namespace BAppearanceKit;


static const char* const kSettingsFile = "PecoBeat/settings";
static const char* const kFrameField = "frame";
static const char* const kRepeatField = "repeat";

static const float kRate = 44100;
static const size_t kSoundFrames = 1024;
static const bigtime_t kClockTime = 20000;
static const int kClocksUntilOff = 100;
	// two seconds without a sound
static const size_t kMostUndo = 50;
static const int kFewestSquares = 4;
static const int kWidestSquares = 6;

enum {
	kMsgPlay = 'wply',
	kMsgSpeed = 'wspd',
	kMsgOpen = 'wopn',
	kMsgSave = 'wsav',
	kMsgSaveAs = 'wsas',
	kMsgNew = 'wnew',
	kMsgMore = 'wmor',
	kMsgUndo = 'wund',
	kMsgRepeat = 'wrep',
	kMsgClock = 'wclk',
	kMsgAdd = 'wadd',			// "key"
	kMsgInstrument = 'wins',	// "instrument", and "key", "volume", "move"
								// or "remove"
	kMsgChangePattern = 'wptn',	// "pattern", and "bars", "copy" or "clear"
	kMsgChangeStep = 'wstp'		// "step", and "pattern", "insert" or "remove"
};


static void
fill_sound(void* cookie, void* buffer, size_t size,
	const media_raw_audio_format& format)
{
	static_cast<BeatPlayer*>(cookie)->Fill(static_cast<float*>(buffer),
		size / (2 * sizeof(float)));
}


// #pragma mark - making the window


BeatWindow::BeatWindow()
	:
	BWindow(BRect(0, 0, px(850), px(470)), kAppName, B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS
			| B_QUIT_ON_WINDOW_CLOSE),
	fModified(false),
	fPattern(0),
	fBar(0),
	fStep(0),
	fFollow(true),
	fRepeat(true),
	fPlayer(kRate),
	fSound(NULL),
	fRunner(NULL),
	fSilent(0),
	fOpenPanel(NULL),
	fSavePanel(NULL)
{
	fNext.what = 0;
	_MakeToolbar();
	fPads = new PadView(&fSong);
	_MakeBottom();
	BOverlayScrollView* const scroll = new BOverlayScrollView("pad scroll",
		fPads, 0, false, true, B_NO_BORDER);
	scroll->SetExplicitMinSize(BSize(fPads->MinSize().width, px(180)));
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fToolbar)
		.Add(scroll)
		.Add(fBottom);

	AddShortcut('N', B_COMMAND_KEY, new BMessage(kMsgNew));
	AddShortcut('O', B_COMMAND_KEY, new BMessage(kMsgOpen));
	AddShortcut('S', B_COMMAND_KEY, new BMessage(kMsgSave));
	AddShortcut('S', B_COMMAND_KEY | B_SHIFT_KEY, new BMessage(kMsgSaveAs));
	AddShortcut('Z', B_COMMAND_KEY, new BMessage(kMsgUndo));

	CenterOnScreen();
	_LoadSettings();
	fPlayer.SetRepeat(fRepeat);
	_UpdateIcons();
	_SetSong(example_song(), "");
}


BeatWindow::~BeatWindow()
{
	delete fRunner;
	if (fSound != NULL)
		fSound->Stop();
	delete fSound;
	delete fOpenPanel;
	delete fSavePanel;
}


void
BeatWindow::_MakeToolbar()
{
	fToolbar = new BChromeView("toolbar", B_HORIZONTAL, px(4),
		B_CHROME_EDGE_BOTTOM);
	fPlay = new BToolButton("play", B_TRANSLATE("Play"),
		new BMessage(kMsgPlay));
	fPlay->SetFilledWhenOn(true);
	fPlay->SetValue(B_CONTROL_ON);
	fPlay->SetToolTip(B_TRANSLATE("Space bar"));
	fSpeedText = new BStringView("speed text", "000");
	BFont large(be_bold_font);
	large.SetSize(be_plain_font->Size() * 19 / 12);
	fSpeedText->SetFont(&large);
	fSpeedText->SetExplicitSize(BSize(large.StringWidth("000") + px(4),
		B_SIZE_UNSET));
	fSpeed = new GlassSlider("speed", NULL, kSlowest, kFastest);
	fSpeed->SetModificationMessage(new BMessage(kMsgSpeed));
	fSpeed->SetBarThickness(px(5));
	fSpeed->SetExplicitSize(BSize(px(130), B_SIZE_UNSET));
	fName = new BStringView("name", "");
	fName->SetFont(be_bold_font);
	fName->SetAlignment(B_ALIGN_CENTER);
	fName->SetTruncation(B_TRUNCATE_END);
	fName->SetExplicitMinSize(BSize(px(60), B_SIZE_UNSET));
	fName->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fOpen = new BToolButton("open", B_TRANSLATE("Open"),
		new BMessage(kMsgOpen));
	fSave = new BToolButton("save", B_TRANSLATE("Save"),
		new BMessage(kMsgSave));
	fMore = new BToolButton("more", R5_GLYPH_MORE, new BMessage(kMsgMore));
	fMore->SetToolTip(B_TRANSLATE("More"));
	BLayoutBuilder::Group<>(fToolbar->GroupLayout())
		.SetInsets(px(8), px(6), px(8), px(6))
		.Add(fPlay)
		.AddStrut(px(14))
		.Add(new BStringView("speed label", B_TRANSLATE("Speed")))
		.Add(fSpeedText)
		.Add(fSpeed)
		.Add(fName)
		.Add(fOpen)
		.Add(fSave)
		.Add(fMore);
}


void
BeatWindow::_MakeBottom()
{
	const auto label = [](const char* text) {
		BStringView* const view = new BStringView(NULL, text);
		view->SetFont(be_bold_font);
		return view;
	};
	fBottom = new BChromeView("bottom", B_HORIZONTAL, px(7),
		B_CHROME_EDGE_TOP);
	fPatterns = new StripView("patterns", kMsgPattern, kMsgPatternMenu,
		false);
	fOrder = new StripView("order", kMsgStep, kMsgStepMenu, true);
	BLayoutBuilder::Group<>(fBottom->GroupLayout())
		.SetInsets(px(18), px(11), px(18), px(11))
		.Add(label(B_TRANSLATE("Pattern")))
		.Add(fPatterns)
		.AddStrut(px(12))
		.Add(label(B_TRANSLATE("Song")))
		.Add(fOrder);
}


// The part of a picture that something is drawn in.
static BRect
drawn_part(const BBitmap* picture)
{
	BRect part;
	const int32 side = picture->Bounds().IntegerWidth() + 1;
	const uint8* const bits = static_cast<const uint8*>(picture->Bits());
	for (int32 y = 0; y < side; y++) {
		for (int32 x = 0; x < side; x++) {
			if (bits[y * picture->BytesPerRow() + x * 4 + 3] != 0) {
				const BRect pixel(x, y, x, y);
				part = part.IsValid() ? part | pixel : pixel;
			}
		}
	}
	return part;
}


// The icons of Haiku have room around them. Beside the symbols, which fill
// their square, they have to be drawn larger, without that room.
static BBitmap*
filled_icon(const uint8* data, size_t size, float side)
{
	BBitmap* icon = r5_vector_icon_bitmap(data, size, side);
	if (icon == NULL)
		return NULL;
	BRect part = drawn_part(icon);
	const float extent = std::max(part.Width(), part.Height()) + 1;
	if (!part.IsValid() || extent >= side)
		return icon;
	BBitmap* const large = r5_vector_icon_bitmap(data, size,
		floorf(side * side / extent));
	if (large == NULL)
		return icon;
	delete icon;
	part = drawn_part(large);
	icon = draw_bitmap(side, [large, part, side](BView* view) {
		view->DrawBitmap(large, BPoint(
			floorf((side - part.Width() - 1) / 2) - part.left,
			floorf((side - part.Height() - 1) / 2) - part.top));
	});
	delete large;
	return icon;
}


void
BeatWindow::_UpdateIcons()
{
	const float side = px(16);
	const auto set = [side](BToolButton* button, const uint8* data,
			size_t size) {
		BBitmap* const icon = filled_icon(data, size, side);
		button->SetIcon(icon, B_CREATE_DISABLED_ICON_BITMAPS);
		delete icon;
	};
	set(fOpen, kDocumentOpen, sizeof(kDocumentOpen));
	set(fSave, kDocumentSave, sizeof(kDocumentSave));
	// As wide as the widest of its two texts, so that nothing moves.
	_UpdatePlay();
	fPlay->SetExplicitSize(BSize(B_SIZE_UNSET, B_SIZE_UNSET));
	float width = 0;
	for (const char* const label : { B_TRANSLATE("Play"),
			B_TRANSLATE("Stop") }) {
		fPlay->SetLabel(label);
		width = std::max(width, fPlay->PreferredSize().width);
	}
	fPlay->SetExplicitSize(BSize(width, B_SIZE_UNSET));
	_UpdatePlay();
}


void
BeatWindow::Show()
{
	BWindow::Show();
	BView* const parts[] = { fToolbar, fBottom };
	show_glass(this, parts, B_COUNT_OF(parts));
}


void
BeatWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	// The space bar plays, whatever has the focus.
	if (message->what == B_KEY_DOWN
		&& BString(message->GetString("bytes", "")) == " ") {
		if (message->GetInt32("be:key_repeat", 0) == 0)
			PostMessage(kMsgPlay);
		return;
	}
	BWindow::DispatchMessage(message, handler);
	if (message->what == B_COLORS_UPDATED && handler == this)
		_UpdateIcons();
}


bool
BeatWindow::QuitRequested()
{
	if (!_MayLeaveSong(BMessage(B_QUIT_REQUESTED)))
		return false;
	_SaveSettings();
	return true;
}


void
BeatWindow::MessageReceived(BMessage* message)
{
	const BPoint where = message->GetPoint("where", BPoint());
	const int32 index = message->GetInt32("index", 0);
	switch (message->what) {
		case kMsgPlay:
			_PlayOrStop();
			break;
		case kMsgSpeed:
			if (fSpeed->Value() != fSong.speed) {
				fSong.speed = fSpeed->Value();
				_Changed();
			}
			break;
		case kMsgClock:
			_Clock();
			break;
		case kMsgNew:
			if (_MayLeaveSong(*message)) {
				// The same drums, and nothing in the patterns.
				Song song;
				for (const Instrument& old : example_song().instruments) {
					Instrument instrument;
					instrument.key = old.key;
					instrument.volume = old.volume;
					song.instruments.push_back(instrument);
				}
				song.order.push_back(0);
				_SetSong(song, "");
			}
			break;
		case kMsgOpen:
			if (fOpenPanel == NULL) {
				BMessenger target(this);
				fOpenPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL,
					B_FILE_NODE, false);
				_StartInMusic(fOpenPanel);
			}
			fOpenPanel->Show();
			break;
		case B_REFS_RECEIVED:
		case B_SIMPLE_DATA:
			_Open(message);
			break;
		case kMsgSave:
			_Save();
			break;
		case kMsgSaveAs:
			_SaveAs();
			break;
		case B_SAVE_REQUESTED:
			_SaveRequested(message);
			break;
		case B_CANCEL:
			fNext.what = 0;
			break;
		case kMsgUndo:
			_Undo();
			break;
		case kMsgRepeat:
			fRepeat = !fRepeat;
			fPlayer.SetRepeat(fRepeat);
			break;
		case kMsgMore:
			_ShowMoreMenu();
			break;

		case kMsgPad:
			_SetPad(message);
			break;
		case kMsgHear:
		{
			const size_t row = message->GetInt32("instrument", 0);
			if (row < fSong.instruments.size() && _StartSound()) {
				fPlayer.Hit(fSong.instruments[row].key,
					fSong.instruments[row].volume);
			}
			break;
		}
		case kMsgAddMenu:
			_ShowAddMenu(where);
			break;
		case kMsgAdd:
			_AddInstrument(message->GetInt32("key", kFirstKey));
			break;
		case kMsgInstrumentMenu:
			_ShowInstrumentMenu(message);
			break;
		case kMsgInstrument:
			_ChangeInstrument(message);
			break;
		case kMsgBar:
			fFollow = false;
			_ShowPattern(fPattern, index);
			break;
		case kMsgPattern:
			fStep = -1;
			_ShowPattern(index, 0);
			if (fPlayer.IsPlaying())
				_PlayFrom(-1, index);
			break;
		case kMsgPatternMenu:
			_ShowPatternMenu(message);
			break;
		case kMsgChangePattern:
			_ChangePattern(message);
			break;
		case kMsgStep:
			_ChooseStep(index);
			break;
		case kMsgStepMenu:
			_ShowStepMenu(message);
			break;
		case kMsgChangeStep:
			_ChangeStep(message);
			break;

		case B_WINDOW_EFFECTS_CHANGED:
			fToolbar->MessageReceived(message);
			fBottom->MessageReceived(message);
			BWindow::MessageReceived(message);
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


// #pragma mark - the song


void
BeatWindow::_SetSong(const Song& song, const char* path)
{
	fPlayer.Stop();
	fSong = song;
	fBefore.clear();
	fPath = path;
	fModified = false;
	fStep = fSong.order.empty() ? -1 : 0;
	fPattern = fStep < 0 ? 0 : fSong.order[0];
	fBar = 0;
	fPlayer.SetSong(fSong);
	fPads->UpdateSize();
	_Update();
}


// Before a change that can be undone.
void
BeatWindow::_Remember()
{
	if (fBefore.size() == kMostUndo)
		fBefore.erase(fBefore.begin());
	fBefore.push_back(fSong);
}


void
BeatWindow::_Changed()
{
	fModified = true;
	fPlayer.SetSong(fSong);
	_Update();
}


void
BeatWindow::_Undo()
{
	if (fBefore.empty())
		return;
	// The speed is not one of the things that are undone.
	const int speed = fSong.speed;
	fSong = fBefore.back();
	fSong.speed = speed;
	fBefore.pop_back();
	fPads->UpdateSize();
	_Changed();
}


// Shows what is in the song now.
void
BeatWindow::_Update()
{
	fStep = std::min(fStep, (int)fSong.order.size() - 1);
	fBar = std::min(fBar, fSong.bars[fPattern] - 1);
	fPads->ShowBar(fPattern, fBar);

	// One more than there is something in, so that there is always a new one.
	const int count = std::min(kPatternCount, std::max({ kFewestSquares,
		fSong.LastPattern() + 2, fPattern + 1 }));
	std::vector<int> patterns;
	for (int i = 0; i < count; i++)
		patterns.push_back(i);
	fPatterns->SetPatterns(patterns, fPattern);
	const float width = strip_width(std::min(count, kWidestSquares));
	if (fPatterns->ExplicitMaxSize().width != width) {
		fPatterns->SetExplicitMinSize(BSize(width,
			fPatterns->ExplicitMinSize().height));
		fPatterns->SetExplicitMaxSize(BSize(width,
			fPatterns->ExplicitMaxSize().height));
	}
	fOrder->SetPatterns(fSong.order, fStep);

	BString speed;
	speed << fSong.speed;
	fSpeedText->SetText(speed);
	if (fSpeed->Value() != fSong.speed)
		fSpeed->SetValue(fSong.speed);
	fName->SetText(fPath.IsEmpty()
		? B_TRANSLATE("New song") : BPath(fPath).Leaf());
	fSave->SetEnabled(fModified);
}


void
BeatWindow::_ShowPattern(int pattern, int bar)
{
	fPattern = std::max(0, std::min(kPatternCount - 1, pattern));
	fBar = bar;
	_Update();
}


// #pragma mark - playing


bool
BeatWindow::_StartSound()
{
	if (fSound == NULL) {
		media_raw_audio_format format = {};
		format.frame_rate = kRate;
		format.channel_count = 2;
		format.format = media_raw_audio_format::B_AUDIO_FLOAT;
		format.byte_order = B_MEDIA_HOST_ENDIAN;
		format.buffer_size = kSoundFrames * 2 * sizeof(float);
		fSound = new BSoundPlayer(&format, kAppName, fill_sound, NULL,
			&fPlayer);
		const status_t status = fSound->InitCheck();
		if (status != B_OK) {
			delete fSound;
			fSound = NULL;
			warn(B_TRANSLATE("There is no sound. Look at Media in "
				"Settings."), status);
			return false;
		}
	}
	fSilent = 0;
	if (fRunner == NULL) {
		// It stops itself when nothing sounds any more (_Clock()).
		fSound->Start();
		fSound->SetHasData(true);
		_StartClock();
	}
	return true;
}


void
BeatWindow::_StartClock()
{
	const BMessage clock(kMsgClock);
	fRunner = new BMessageRunner(BMessenger(this), &clock, kClockTime);
}


void
BeatWindow::_PlayOrStop()
{
	fPlay->SetValue(B_CONTROL_ON);
	if (fPlayer.IsPlaying()) {
		fPlayer.Stop();
		fPads->SetNow(-1);
		_UpdatePlay();
	} else
		_PlayFrom(fStep, fPattern);
}


// The song from this step on, or with -1 only the pattern, again and again.
void
BeatWindow::_PlayFrom(int step, int pattern)
{
	if (!_StartSound())
		return;
	BeatPlace place;
	place.step = step;
	place.pattern = pattern;
	fFollow = true;
	fPlayer.Play(place);
	_UpdatePlay();
}


void
BeatWindow::_UpdatePlay()
{
	const bool plays = fPlayer.IsPlaying();
	fPlay->SetLabel(plays ? B_TRANSLATE("Stop") : B_TRANSLATE("Play"));
	const rgb_color color
		= r5_label_color_on(ui_color(B_CONTROL_HIGHLIGHT_COLOR));
	const float side = px(16);
	BBitmap* const icon = plays
		? r5_glyph_bitmap(R5_GLYPH_SQUARE, side, color)
		: draw_bitmap(side, [side, color](BView* view) {
			// R5_GLYPH_TRIANGLE points up.
			view->SetHighColor(color);
			view->FillTriangle(BPoint(side * 0.22f, side * 0.12f),
				BPoint(side * 0.22f, side * 0.84f),
				BPoint(side * 0.86f, side * 0.48f));
		});
	fPlay->SetIcon(icon);
	delete icon;
}


void
BeatWindow::_Clock()
{
	if (fPlayer.IsPlaying()) {
		fSilent = 0;
		const BeatPlace place = fPlayer.Place();
		const int bar = place.tick / kTicksPerBar;
		if (fFollow && (place.pattern != fPattern || bar != fBar
				|| place.step != fStep)) {
			fStep = place.step;
			_ShowPattern(place.pattern, bar);
		}
		fPads->SetNow(place.pattern == fPattern && bar == fBar
			? place.tick % kTicksPerBar / kTicksPerPad : -1);
		return;
	}
	if (fSilent == 0) {
		// The end of the song, or a drum that was heard on its own.
		fPads->SetNow(-1);
		_UpdatePlay();
	}
	fSilent = fPlayer.IsSilent() ? fSilent + 1 : 1;
	if (fSilent > kClocksUntilOff) {
		delete fRunner;
		fRunner = NULL;
		fSound->Stop();
	}
}


// #pragma mark - files


// False when the person wants to stay, or when the song is saved first; then
// "next" comes again after that.
bool
BeatWindow::_MayLeaveSong(const BMessage& next)
{
	if (!fModified)
		return true;
	BString text(B_TRANSLATE("Save the changes to \"%song%\" first?"));
	text.ReplaceFirst("%song%", fName->Text());
	BAlert* const alert = new BAlert(kAppName, text,
		B_TRANSLATE("Don't save"), B_TRANSLATE("Cancel"),
		B_TRANSLATE("Save"), B_WIDTH_AS_USUAL, B_OFFSET_SPACING,
		B_WARNING_ALERT);
	alert->SetShortcut(1, B_ESCAPE);
	// With Command+Q the application asks this and keeps the window locked. The
	// messages of the clock would then fill the port of the window, and clicks
	// would get lost.
	const bool clock = fRunner != NULL;
	delete fRunner;
	fRunner = NULL;
	const int32 answer = alert->Go();
	if (clock)
		_StartClock();
	switch (answer) {
		case 0:
			fModified = false;
			return true;
		case 2:
			if (!fPath.IsEmpty())
				return _Save();
			fNext = next;
			_SaveAs();
			return false;
		default:
			return false;
	}
}


void
BeatWindow::_Open(const BMessage* refs)
{
	entry_ref ref;
	if (refs->FindRef("refs", &ref) != B_OK || !_MayLeaveSong(*refs))
		return;
	BEntry entry(&ref, true);
	BPath path;
	Song song;
	status_t status = entry.GetPath(&path);
	if (status == B_OK)
		status = read_song(path.Path(), &song);
	if (status == B_OK)
		_SetSong(song, path.Path());
	else if (status == B_BAD_TYPE || status == B_NOT_A_MESSAGE)
		warn(B_TRANSLATE("This is not a song of PecoBeat."));
	else
		warn(B_TRANSLATE("The song cannot be opened."), status);
}


bool
BeatWindow::_Save()
{
	if (fPath.IsEmpty()) {
		_SaveAs();
		return false;
	}
	const status_t status = write_song(fPath, fSong);
	if (status != B_OK) {
		warn(B_TRANSLATE("The song cannot be saved."), status);
		return false;
	}
	fModified = false;
	_Update();
	return true;
}


// A new panel begins beside the song, or in the person's Music folder. After
// that it stays where the person went.
void
BeatWindow::_StartInMusic(BFilePanel* panel)
{
	BPath folder(fPath);
	if (fPath.IsEmpty() || folder.GetParent(&folder) != B_OK) {
		if (r5_find_user_folder(R5_USER_MUSIC_FOLDER, &folder) != B_OK)
			return;
	}
	BEntry entry(folder.Path());
	if (entry.IsDirectory())
		panel->SetPanelDirectory(&entry);
}


void
BeatWindow::_SaveAs()
{
	if (fSavePanel == NULL) {
		BMessenger target(this);
		fSavePanel = new BFilePanel(B_SAVE_PANEL, &target, NULL, 0, false);
		_StartInMusic(fSavePanel);
	}
	fSavePanel->SetSaveText(fName->Text());
	fSavePanel->Show();
}


void
BeatWindow::_SaveRequested(const BMessage* message)
{
	BMessage next(fNext);
	fNext.what = 0;
	entry_ref folder;
	const char* name;
	if (message->FindRef("directory", &folder) != B_OK
		|| message->FindString("name", &name) != B_OK) {
		return;
	}
	const BString before(fPath);
	fPath = BPath(BPath(&folder).Path(), name).Path();
	if (!_Save()) {
		fPath = before;
		_Update();
	} else if (next.what != 0)
		PostMessage(&next);
}


void
BeatWindow::_LoadSettings()
{
	BMessage settings;
	read_message(settings_file(kSettingsFile), &settings);
	fRepeat = settings.GetBool(kRepeatField, true);
	BRect frame;
	if (settings.FindRect(kFrameField, &frame) == B_OK) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
		MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
	}
}


void
BeatWindow::_SaveSettings()
{
	BMessage settings;
	settings.AddRect(kFrameField, Frame());
	settings.AddBool(kRepeatField, fRepeat);
	write_message(settings_file(kSettingsFile), settings);
}


// #pragma mark - instruments


void
BeatWindow::_SetPad(const BMessage* message)
{
	const int32 row = message->GetInt32("instrument", 0);
	const int32 pattern = message->GetInt32("pattern", 0);
	const int32 pad = message->GetInt32("pad", 0);
	const bool on = message->GetBool("on", false);
	if (row >= (int32)fSong.instruments.size())
		return;
	// The pads of one stroke are undone together.
	if (message->GetBool("first", false)) {
		_Remember();
		if (on && !fPlayer.IsPlaying() && _StartSound()) {
			fPlayer.Hit(fSong.instruments[row].key,
				fSong.instruments[row].volume);
		}
	}
	fSong.SetPad(row, pattern, pad, on);
	_Changed();
}


void
BeatWindow::_AddInstrument(int key)
{
	_Remember();
	Instrument instrument;
	instrument.key = key;
	fSong.instruments.push_back(instrument);
	fPads->UpdateSize();
	_Changed();
	if (_StartSound())
		fPlayer.Hit(key, instrument.volume);
}


void
BeatWindow::_ChangeInstrument(const BMessage* message)
{
	const int32 row = message->GetInt32("instrument", 0);
	const int32 count = fSong.instruments.size();
	if (row >= count)
		return;
	_Remember();
	Instrument& instrument = fSong.instruments[row];
	instrument.key = message->GetInt32("key", instrument.key);
	instrument.volume = message->GetInt32("volume", instrument.volume);
	const int32 other = row + message->GetInt32("move", 0);
	if (other != row && other >= 0 && other < count)
		std::swap(instrument, fSong.instruments[other]);
	const bool remove = message->GetBool("remove", false);
	if (remove) {
		fSong.instruments.erase(fSong.instruments.begin() + row);
		fPads->UpdateSize();
	}
	_Changed();
	if (!remove && other == row && !fPlayer.IsPlaying() && _StartSound()) {
		fPlayer.Hit(fSong.instruments[row].key,
			fSong.instruments[row].volume);
	}
}


static BPopUpMenu*
new_menu()
{
	BPopUpMenu* const menu = new BPopUpMenu("menu", false, false);
	menu->SetAsyncAutoDestruct(true);
	return menu;
}


// The targets of the items in the menus inside it, too.
static void
set_target(BMenu* menu, BHandler* target)
{
	menu->SetTargetForItems(target);
	for (int32 i = 0; i < menu->CountItems(); i++) {
		if (BMenu* const inside = menu->SubmenuAt(i))
			set_target(inside, target);
	}
}


void
BeatWindow::_ShowAddMenu(BPoint where)
{
	BPopUpMenu* const menu = new_menu();
	add_drums(menu, BMessage(kMsgAdd), -1);
	set_target(menu, this);
	menu->Go(where, true, true, true);
}


void
BeatWindow::_ShowInstrumentMenu(const BMessage* message)
{
	static const struct {
		const char*	name;
		int			volume;
	} kVolumes[] = {
		{ B_TRANSLATE_MARK("Loudest"), 127 },
		{ B_TRANSLATE_MARK("Loud"), 112 },
		{ B_TRANSLATE_MARK("Normal"), 95 },
		{ B_TRANSLATE_MARK("Soft"), 72 },
		{ B_TRANSLATE_MARK("Softest"), 48 }
	};
	const int32 row = message->GetInt32("instrument", 0);
	if (row >= (int32)fSong.instruments.size())
		return;
	const Instrument& instrument = fSong.instruments[row];
	BMessage change(kMsgInstrument);
	change.AddInt32("instrument", row);
	BPopUpMenu* const menu = new_menu();
	BMenu* const sound = new BMenu(B_TRANSLATE("Sound"));
	add_drums(sound, change, instrument.key);
	menu->AddItem(sound);

	BMenu* const volume = new BMenu(B_TRANSLATE("Volume"));
	int nearest = 0;
	for (int i = 0; i < (int)B_COUNT_OF(kVolumes); i++) {
		BMessage* const choice = new BMessage(change);
		choice->AddInt32("volume", kVolumes[i].volume);
		volume->AddItem(new BMenuItem(
			B_TRANSLATE_NOCOLLECT(kVolumes[i].name), choice));
		if (abs(kVolumes[i].volume - instrument.volume)
				< abs(kVolumes[nearest].volume - instrument.volume)) {
			nearest = i;
		}
	}
	volume->ItemAt(nearest)->SetMarked(true);
	menu->AddItem(volume);
	menu->AddSeparatorItem();

	const auto move = [&](const char* label, int by, bool possible) {
		BMessage* const choice = new BMessage(change);
		choice->AddInt32("move", by);
		BMenuItem* const item = new BMenuItem(label, choice);
		item->SetEnabled(possible);
		menu->AddItem(item);
	};
	move(B_TRANSLATE("Move up"), -1, row > 0);
	move(B_TRANSLATE("Move down"), 1,
		row + 1 < (int32)fSong.instruments.size());
	BMessage* const remove = new BMessage(change);
	remove->AddBool("remove", true);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Remove"), remove));
	set_target(menu, this);
	menu->Go(message->GetPoint("where", BPoint()), true, true, true);
}


// #pragma mark - patterns


BMenu*
BeatWindow::_MakePatternMenu(int pattern, BMenu* menu)
{
	BMessage change(kMsgChangePattern);
	change.AddInt32("pattern", pattern);
	BMenu* const length = new BMenu(B_TRANSLATE("Length"));
	for (int bars = 1; bars <= kMostBars; bars++) {
		BMessage* const choice = new BMessage(change);
		choice->AddInt32("bars", bars);
		BString label(bars == 1
			? B_TRANSLATE("1 bar") : B_TRANSLATE("%count% bars"));
		label.ReplaceFirst("%count%", BString() << bars);
		BMenuItem* const item = new BMenuItem(label, choice);
		item->SetMarked(fSong.bars[pattern] == bars);
		length->AddItem(item);
	}
	menu->AddItem(length);
	BMenu* const copy = new BMenu(B_TRANSLATE("Copy to"));
	for (int to = 0; to < kPatternCount; to++) {
		if (to == pattern)
			continue;
		BMessage* const choice = new BMessage(change);
		choice->AddInt32("copy", to);
		copy->AddItem(new BMenuItem(BString() << pattern_letter(to), choice));
	}
	menu->AddItem(copy);
	BMessage* const clear = new BMessage(change);
	clear->AddBool("clear", true);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Clear"), clear));
	return menu;
}


void
BeatWindow::_ShowPatternMenu(const BMessage* message)
{
	BPopUpMenu* const menu = new_menu();
	_MakePatternMenu(message->GetInt32("index", 0), menu);
	set_target(menu, this);
	menu->Go(message->GetPoint("where", BPoint()), true, true, true);
}


void
BeatWindow::_ChangePattern(const BMessage* message)
{
	const int32 pattern = message->GetInt32("pattern", 0);
	_Remember();
	fSong.bars[pattern] = message->GetInt32("bars", fSong.bars[pattern]);
	int32 to;
	if (message->FindInt32("copy", &to) == B_OK)
		fSong.CopyPattern(pattern, to);
	if (message->GetBool("clear", false))
		fSong.ClearPattern(pattern);
	_Changed();
}


void
BeatWindow::_ChooseStep(int step)
{
	const int count = fSong.order.size();
	if (step >= count) {
		if (count >= kLongestSong)
			return;
		_Remember();
		fSong.order.push_back(fPattern);
		_Changed();
		return;
	}
	fStep = step;
	_ShowPattern(fSong.order[step], 0);
	if (fPlayer.IsPlaying())
		_PlayFrom(step, fPattern);
}


void
BeatWindow::_ShowStepMenu(const BMessage* message)
{
	const int32 step = message->GetInt32("index", 0);
	if (step >= (int32)fSong.order.size())
		return;
	BMessage change(kMsgChangeStep);
	change.AddInt32("step", step);
	BPopUpMenu* const menu = new_menu();
	const auto add = [&](const char* label, const char* field, int marked) {
		BMenu* const patterns = new BMenu(label);
		for (int i = 0; i < kPatternCount; i++) {
			BMessage* const choice = new BMessage(change);
			choice->AddInt32(field, i);
			BMenuItem* const item = new BMenuItem(
				BString() << pattern_letter(i), choice);
			item->SetMarked(i == marked);
			patterns->AddItem(item);
		}
		menu->AddItem(patterns);
	};
	add(B_TRANSLATE("Pattern"), "pattern", fSong.order[step]);
	add(B_TRANSLATE("Insert before"), "insert", -1);
	menu->ItemAt(1)->SetEnabled(fSong.order.size() < kLongestSong);
	BMessage* const remove = new BMessage(change);
	remove->AddBool("remove", true);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Remove"), remove));
	set_target(menu, this);
	menu->Go(message->GetPoint("where", BPoint()), true, true, true);
}


void
BeatWindow::_ChangeStep(const BMessage* message)
{
	const int32 step = message->GetInt32("step", 0);
	if (step >= (int32)fSong.order.size())
		return;
	_Remember();
	int32 pattern;
	if (message->FindInt32("pattern", &pattern) == B_OK)
		fSong.order[step] = pattern;
	else if (message->FindInt32("insert", &pattern) == B_OK)
		fSong.order.insert(fSong.order.begin() + step, pattern);
	else
		fSong.order.erase(fSong.order.begin() + step);
	fStep = std::min(fStep, (int)fSong.order.size() - 1);
	if (fStep >= 0)
		fPattern = fSong.order[fStep];
	_Changed();
}


void
BeatWindow::_ShowMoreMenu()
{
	BPopUpMenu* const menu = new_menu();
	menu->AddItem(new BMenuItem(B_TRANSLATE("New song"),
		new BMessage(kMsgNew), 'N'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Save as" B_UTF8_ELLIPSIS),
		new BMessage(kMsgSaveAs), 'S', B_SHIFT_KEY));
	menu->AddSeparatorItem();
	BMenuItem* const undo = new BMenuItem(B_TRANSLATE("Undo"),
		new BMessage(kMsgUndo), 'Z');
	undo->SetEnabled(!fBefore.empty());
	menu->AddItem(undo);
	BString label(B_TRANSLATE("Pattern %letter%"));
	label.ReplaceFirst("%letter%", BString() << pattern_letter(fPattern));
	menu->AddItem(_MakePatternMenu(fPattern, new BMenu(label)));
	BMenuItem* const repeat = new BMenuItem(B_TRANSLATE("Repeat the song"),
		new BMessage(kMsgRepeat));
	repeat->SetMarked(fRepeat);
	menu->AddItem(repeat);
	menu->AddSeparatorItem();
	BMenuItem* const about = new BMenuItem(
		B_TRANSLATE("About PecoBeat" B_UTF8_ELLIPSIS),
		new BMessage(B_ABOUT_REQUESTED));
	menu->AddItem(about);
	set_target(menu, this);
	about->SetTarget(be_app);
	menu->Go(fMore->ConvertToScreen(fMore->Bounds().LeftBottom()), true, true,
		true);
}
