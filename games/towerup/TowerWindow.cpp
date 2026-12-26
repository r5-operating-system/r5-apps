/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of TowerUp: what can be built at the left, the tower in the
 * middle, and at the right what was clicked.
 */


#include "TowerWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Catalog.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>

#include <algorithm>
#include <math.h>

#include <AccentButton.h>
#include <ChromeView.h>
#include <OverlayScrollView.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <SegmentedControl.h>
#include <TextField.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include "BuildPalette.h"
#include "GameSettings.h"
#include "HelpWindow.h"
#include "InfoPanel.h"
#include "MapView.h"
#include "Texts.h"
#include "Towers.h"
#include "TowerView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TowerWindow"


using BAppearanceKit::BAccentButton;
using BAppearanceKit::BChromeView;
using BAppearanceKit::BOverlayScrollView;
using BAppearanceKit::BSegmentedControl;
using BAppearanceKit::BTextField;
using BAppearanceKit::BToolButton;
using BAppearanceKit::BToolSeparator;


enum {
	kMsgSpeed = 'sped',
	kMsgPause = 'paus',
	kMsgMood = 'mood',
	kMsgRentView = 'rntv',
	kMsgRemoveTool = 'rmtl',
	kMsgZoomIn = 'zmin',
	kMsgZoomOut = 'zmou',
	kMsgSidePanel = 'side',
	kMsgMore = 'more',
	kMsgNewsList = 'nwls',
	kMsgTaskMain = 'tmai',
	kMsgTaskOther = 'toth',
	kMsgSave = 'save',
	kMsgNew = 'newt',
	kMsgOpen = 'opnt',
	kMsgRenameTower = 'rent',
	kMsgNewName = 'nnam',
	kMsgFolder = 'fold',
	kMsgSound = 'sond',
	kMsgCard = 'card',
	kMsgHelp = 'help'
};

enum {
	kNoTask = 0,
	kFireTask,
	kFightTask,
	kThreatTask
};

static const char* const kSettings = "TowerUp";
static const char* const kFields[] = { "window frame", "tower", "sound",
	"card", "panel", "zoom", "left", "floor" };
static const bigtime_t kSaveTime = 60 * 1000000LL;
static const bigtime_t kHoverTime = 4 * 1000000LL;
static const int kSpeedSteps[] = { 0, 1, 3, 10 };
static const size_t kMostNews = 20;

const char* const TowerWindow::kSounds[] = { "build.wav", "remove.wav",
	"no.wav", "money.wav", "star.wav", "alarm.wav", "news.wav", "pick.wav" };


// The name of a tower
class NameWindow : public BWindow {
public:
	NameWindow(BRect over, const BString& name, BMessenger target)
		:
		BWindow(BRect(0, 0, 10, 10), B_TRANSLATE("Name of the tower"),
			B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE
				| B_NOT_MINIMIZABLE | B_CLOSE_ON_ESCAPE
				| B_AUTO_UPDATE_SIZE_LIMITS),
		fTarget(target)
	{
		fField = new BTextField("name");
		fField->SetText(name);
		fField->TextView()->SetMaxBytes(60);
		fField->TextView()->DisallowChar('/');
		fField->SetExplicitMinSize(BSize(be_plain_font->Size() * 22,
			B_SIZE_UNSET));
		BAccentButton* const use = new BAccentButton("use",
			B_TRANSLATE("OK"), new BMessage(kMsgNewName));
		BButton* const cancel = new BButton("cancel", B_TRANSLATE("Cancel"),
			new BMessage(B_QUIT_REQUESTED));
		BLayoutBuilder::Group<>(this, B_VERTICAL)
			.SetInsets(B_USE_WINDOW_INSETS)
			.Add(fField)
			.AddGroup(B_HORIZONTAL)
				.AddGlue()
				.Add(cancel)
				.Add(use)
				.End();
		SetDefaultButton(use);
		CenterIn(over);
		fField->MakeFocus();
		fField->TextView()->SelectAll();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == kMsgNewName) {
			BString name(fField->Text());
			name.Trim();
			BMessage chosen(kMsgNewName);
			chosen.AddString("name", name);
			fTarget.SendMessage(&chosen);
			Quit();
		} else
			BWindow::MessageReceived(message);
	}

private:
	BMessenger		fTarget;
	BTextField*		fField;
};


// #pragma mark -


TowerWindow::TowerWindow()
	:
	BWindow(BRect(0, 0, 1240, 780), "TowerUp", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fTaskKind(kNoTask),
	fSounds("sounds", kSounds, kSoundCount),
	fHoverUntil(0),
	fUsesCard(true),
	fHasPictures(false),
	fClosing(false),
	fStarted(false),
	fSpeedBefore(1),
	fTurn(0),
	fSaveRunner(NULL)
{
	BAppearanceKit::set_window_glass(this, true);
	_MakeLayout();

	AddShortcut('S', B_COMMAND_KEY, new BMessage(kMsgSave));
	AddShortcut('N', B_COMMAND_KEY, new BMessage(kMsgNew));
	AddShortcut('+', B_COMMAND_KEY, new BMessage(kMsgZoomIn));
	AddShortcut('=', B_COMMAND_KEY, new BMessage(kMsgZoomIn));
	AddShortcut('-', B_COMMAND_KEY, new BMessage(kMsgZoomOut));
	AddShortcut('P', B_COMMAND_KEY, new BMessage(kMsgPause));
	AddShortcut('?', B_COMMAND_KEY, new BMessage(B_ABOUT_REQUESTED));
	AddShortcut('/', B_COMMAND_KEY | B_SHIFT_KEY,
		new BMessage(B_ABOUT_REQUESTED));
	_LoadSettings();
	_Update();
}


TowerWindow::~TowerWindow()
{
	delete fSaveRunner;
}


BView*
TowerWindow::_MakeFigure(int which, const char* note)
{
	BGroupView* const figure = new BGroupView(B_VERTICAL, 0);
	fValues[which] = new BStringView("value", "");
	fValues[which]->SetFont(be_bold_font);
	fNotes[which] = new BStringView("note", note);
	BFont small(be_plain_font);
	small.SetSize(roundf(small.Size() * 0.9f));
	fNotes[which]->SetFont(&small);
	fNotes[which]->SetHighColor(mix_color(ui_color(B_PANEL_BACKGROUND_COLOR),
		ui_color(B_PANEL_TEXT_COLOR), 160));
	const float width = roundf(be_plain_font->Size()
		* (which == kStarsFigure ? 6 : 10));
	for (BStringView* const view : { fValues[which], fNotes[which] }) {
		view->SetExplicitSize(BSize(width, B_SIZE_UNSET));
		view->SetTruncation(B_TRUNCATE_END);
		figure->GroupLayout()->AddView(view);
	}
	return figure;
}


void
TowerWindow::_MakeLayout()
{
	fTower = new TowerView();
	fPalette = new BuildPalette();
	fMap = new MapView(fTower);
	fInfo = new InfoPanel(fTower);

	fSpeeds = new BSegmentedControl("speed", new BMessage(kMsgSpeed));
	fSpeeds->AddSegment(B_TRANSLATE("Pause"));
	fSpeeds->AddSegment("1\xC3\x97");
	fSpeeds->AddSegment("3\xC3\x97");
	fSpeeds->AddSegment("10\xC3\x97");
	fSpeeds->SetAccentChosen(true);
	fSpeeds->SetValue(1);
	fSpeeds->SetToolTip(B_TRANSLATE("How fast the time goes by"));

	const auto button = [](const char* name, int32 glyph, uint32 what,
			const char* tip, bool toggle) {
		BToolButton* const made = new BToolButton(name, glyph,
			new BMessage(what));
		made->SetToolTip(tip);
		made->SetToggle(toggle);
		return made;
	};
	fMood = button("mood", R5_GLYPH_PEOPLE, kMsgMood,
		B_TRANSLATE("Show how people like it"), true);
	fRent = button("rent", R5_GLYPH_CARD, kMsgRentView,
		B_TRANSLATE("Show the rents"), true);
	fRemove = button("remove", R5_GLYPH_CROSS, kMsgRemoveTool,
		B_TRANSLATE("Remove something"), true);
	fSide = button("side", R5_GLYPH_PANEL, kMsgSidePanel,
		B_TRANSLATE("Show the panel at the right"), true);
	fSide->SetValue(B_CONTROL_ON);
	fMore = button("more", R5_GLYPH_MORE, kMsgMore, B_TRANSLATE("More"),
		false);
	BToolButton* const closer = new BToolButton("closer", "+",
		new BMessage(kMsgZoomIn));
	closer->SetToolTip(B_TRANSLATE("Closer"));
	BToolButton* const farther = new BToolButton("farther", "\xE2\x88\x92",
		new BMessage(kMsgZoomOut));
	farther->SetToolTip(B_TRANSLATE("Farther away"));

	fTop = new BChromeView("top", B_HORIZONTAL, 8,
		BAppearanceKit::B_CHROME_EDGE_BOTTOM);
	BLayoutBuilder::Group<>(fTop->GroupLayout())
		.SetInsets(12, 7, 12, 8)
		.Add(fSpeeds)
		.Add(new BToolSeparator())
		.Add(_MakeFigure(kTimeFigure, ""))
		.Add(_MakeFigure(kMoneyFigure, ""))
		.Add(_MakeFigure(kPeopleFigure, ""))
		.Add(_MakeFigure(kStarsFigure, ""))
		.AddGlue()
		.Add(fMood)
		.Add(fRent)
		.Add(new BToolSeparator())
		.Add(farther)
		.Add(closer)
		.Add(new BToolSeparator())
		.Add(fRemove)
		.Add(fSide)
		.Add(fMore);

	fLeft = new BChromeView("left", B_VERTICAL, 12,
		BAppearanceKit::B_CHROME_EDGE_RIGHT);
	fPalette->SetExplicitMinSize(BSize(roundf(be_plain_font->Size() * 19),
		B_SIZE_UNSET));
	fPalette->SetExplicitMaxSize(BSize(roundf(be_plain_font->Size() * 19),
		B_SIZE_UNSET));
	BLayoutBuilder::Group<>(fLeft->GroupLayout())
		.SetInsets(12)
		.Add(fPalette, 1)
		.Add(fMap, 0);

	fRight = new BChromeView("right", B_VERTICAL, 0,
		BAppearanceKit::B_CHROME_EDGE_LEFT);
	BOverlayScrollView* const scroll = new BOverlayScrollView("scroll",
		fInfo, 0, false, true, B_NO_BORDER);
	BLayoutBuilder::Group<>(fRight->GroupLayout())
		.SetInsets(12, 12, 12, 12)
		.Add(scroll);

	fBottom = new BChromeView("bottom", B_HORIZONTAL, 8,
		BAppearanceKit::B_CHROME_EDGE_TOP);
	fNewsButton = new BToolButton("news", R5_GLYPH_BULLETED_LIST,
		new BMessage(kMsgNewsList));
	fNewsButton->SetToolTip(B_TRANSLATE("What happened"));
	fLine = new BStringView("line", "");
	fLine->SetTruncation(B_TRUNCATE_END);
	fLine->SetExplicitMinSize(BSize(100, B_SIZE_UNSET));
	fLine->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	BLayoutBuilder::Group<>(fBottom->GroupLayout())
		.SetInsets(12, 5, 12, 5)
		.Add(fNewsButton)
		.Add(fLine);

	BChromeView* const task = new BChromeView("task", B_HORIZONTAL, 10,
		BAppearanceKit::B_CHROME_EDGE_TOP);
	fTask = task;
	fTaskText = new BStringView("text", "");
	fTaskText->SetFont(be_bold_font);
	fTaskText->SetTruncation(B_TRUNCATE_END);
	fTaskText->SetExplicitMinSize(BSize(100, B_SIZE_UNSET));
	fTaskText->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fTaskMain = new BAccentButton("main", "", new BMessage(kMsgTaskMain));
	fTaskOther = new BButton("other", "", new BMessage(kMsgTaskOther));
	BLayoutBuilder::Group<>(task->GroupLayout())
		.SetInsets(14, 10, 14, 10)
		.Add(fTaskText)
		.Add(fTaskOther)
		.Add(fTaskMain);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fTop)
		.AddGroup(B_HORIZONTAL, 0, 1)
			.Add(fLeft, 0)
			.AddGroup(B_VERTICAL, 0, 1)
				.Add(fTower, 1)
				.Add(fTask, 0)
				.End()
			.Add(fRight, 0)
			.End()
		.Add(fBottom);
	fTask->Hide();
}


void
TowerWindow::Show()
{
	BWindow::Show();
	if (fStarted || IsHidden())
		return;
	fStarted = true;
	if (Lock()) {
		for (BView* const view : { (BView*)fTop, (BView*)fLeft,
				(BView*)fRight, (BView*)fBottom, fTask }) {
			BAppearanceKit::set_chrome_glass(view);
		}
		fTower->MakeFocus();
		Unlock();
	}
	fTower->Start();
	const BMessage save(kMsgSave);
	fSaveRunner = new BMessageRunner(BMessenger(this), &save, kSaveTime);
}


void
TowerWindow::Minimize(bool minimize)
{
	fTower->SetMinimized(minimize);
	BWindow::Minimize(minimize);
}


bool
TowerWindow::QuitRequested()
{
	if (!fClosing) {
		if (!_Save()) {
			BAlert* const alert = new BAlert("save",
				B_TRANSLATE("The tower could not be saved. What you built "
					"since the last time will be gone."),
				B_TRANSLATE("Stay here"), B_TRANSLATE("Quit"), NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			if (alert->Go() == 0)
				return false;
		}
		fClosing = true;
		_SaveSettings();
		delete fSaveRunner;
		fSaveRunner = NULL;
	}
	// A card that draws may need this window until its thread has stopped:
	// it says so with kMsgPainterStopped, and that closes the window.
	if (!fTower->IsRunning())
		return true;
	fTower->Stop();
	return false;
}


// #pragma mark - keeping it


void
TowerWindow::_LoadSettings()
{
	BMessage settings;
	load_game_settings(kSettings, settings);
	fSounds.SetEnabled(settings.GetBool("sound", true));
	fUsesCard = settings.GetBool("card", true);
	fTower->SetUseCard(fUsesCard);
	if (!settings.GetBool("panel", true)) {
		fSide->SetValue(B_CONTROL_OFF);
		fRight->Hide();
	}

	BRect frame;
	if (settings.FindRect("window frame", &frame) == B_OK && frame.IsValid()
		&& frame.Width() >= 200) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
		keep_game_window_on_screen(this);
	} else {
		BSize largest;
		const BRect room = game_window_room(this, largest);
		ResizeTo(std::min(1360.0f, largest.width),
			std::min(840.0f, largest.height));
		CenterIn(room);
	}

	const std::vector<BString> names = tower_names();
	const BString last(settings.GetString("tower", ""));
	if (std::find(names.begin(), names.end(), last) != names.end()) {
		_Open(last);
		const View view = { settings.GetFloat("zoom", 0),
			settings.GetFloat("left", 0), settings.GetFloat("floor", 0) };
		if (view.zoom > 0)
			fTower->Jump(view);
	}
	if (fName.IsEmpty())
		_Rename(new_tower_name());
}


void
TowerWindow::_SaveSettings()
{
	BMessage settings;
	settings.AddRect("window frame", Frame());
	settings.AddString("tower", fName);
	settings.AddBool("sound", fSounds.IsEnabled());
	settings.AddBool("card", fUsesCard);
	settings.AddBool("panel", fSide->Value() == B_CONTROL_ON);
	const View view = fTower->Looks();
	settings.AddFloat("zoom", view.zoom);
	settings.AddFloat("left", view.x);
	settings.AddFloat("floor", view.floor);
	save_game_settings(kSettings, settings, kFields,
		sizeof(kFields) / sizeof(kFields[0]));
}


bool
TowerWindow::_Save()
{
	fTower->LockWorld();
	// An empty piece of ground is not worth a file.
	const bool any = fTower->TheWorld().Changes() > 0
		|| fTower->TheWorld().TopFloor() >= 0;
	const std::string data = any ? fTower->TheWorld().Save()
		: std::string();
	fTower->UnlockWorld();
	return !any || save_tower(fName, data) == B_OK;
}


void
TowerWindow::_Rename(const BString& name)
{
	fName = name;
	BString title(name);
	title << " \xE2\x80\x93 TowerUp";
	SetTitle(title);
}


void
TowerWindow::_Open(const BString& name)
{
	std::string data;
	World* const world = new World();
	if (load_tower(name, data) != B_OK || !world->Load(data)) {
		delete world;
		BString text(B_TRANSLATE("The tower \"%name%\" cannot be read. "
			"Nothing was changed in its file."));
		text.ReplaceFirst("%name%", name);
		BAlert* const alert = new BAlert("open", text, B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
		alert->Go(NULL);
		return;
	}
	fTower->SetWorld(world);
	_Rename(name);
	fNews.clear();
	_Pick(-1, -1, -1);
	_PutToolAway();
}


void
TowerWindow::_StartNew()
{
	const BString name = new_tower_name();
	fTower->SetWorld(new World((uint32_t)system_time()));
	const View view = { 22, 88, -2.2f };
	fTower->Jump(view);
	_Rename(name);
	fNews.clear();
	_Pick(-1, -1, -1);
	_PutToolAway();
	_SetSpeed(1);
}


// #pragma mark - the texts


void
TowerWindow::_Update()
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const auto set = [](BStringView* view, const BString& text) {
		if (text != view->Text())
			view->SetText(text);
	};
	BString time(time_text(world.Minute()));
	time << "  \xC2\xB7  " << (world.IsWeekend() ? B_TRANSLATE("Weekend")
		: B_TRANSLATE("Workday"));
	set(fValues[kTimeFigure], time);
	BString day(day_text(world));
	set(fNotes[kTimeFigure], day);
	set(fValues[kMoneyFigure], money_text(world.Money()));
	BString season(B_TRANSLATE("This season %money%"));
	season.ReplaceFirst("%money%", money_text(world.ThisQuarter().Total()));
	set(fNotes[kMoneyFigure], season);
	BString people(B_TRANSLATE("%number% people"));
	people.ReplaceFirst("%number%", number_text(world.Population()));
	set(fValues[kPeopleFigure], people);
	if (world.Stars() < 6) {
		BString next(B_TRANSLATE("Next star at %number%"));
		next.ReplaceFirst("%number%",
			number_text(world.PeopleFor(world.Stars() + 1)));
		set(fNotes[kPeopleFigure], next);
	} else
		set(fNotes[kPeopleFigure], B_TRANSLATE("A real Tower"));
	set(fValues[kStarsFigure], stars_text(std::min(5, world.Stars())));
	set(fNotes[kStarsFigure], weather_name(world.TheWeather()));
	fPalette->SetStars(std::min(5, world.Stars()));
	_UpdateTask(world);
	fTower->UnlockWorld();

	// What it costs, or the last news
	BString line(fHover);
	if (line.IsEmpty() && system_time() < fHoverUntil)
		line = fLine->Text();
	else if (line.IsEmpty() && !fNews.empty())
		line = fNews.front().text;
	else if (line.IsEmpty())
		line = B_TRANSLATE("Choose something at the left to build it.");
	set(fLine, line);

	if (!fHasPictures && fTower->Pictures() != NULL) {
		fHasPictures = true;
		float scale = 1;
		if (r5_window_scale(this, &scale) != B_OK || scale <= 0)
			scale = 1;
		fPalette->SetPictures(*fTower->Pictures(), scale);
	}
	fInfo->Refresh();
	if (fTurn++ % 2 == 0)
		fMap->Refresh();
}


// A fire or a threat asks for a choice.
void
TowerWindow::_UpdateTask(const World& world)
{
	const int task = world.IsThreatened() ? kThreatTask
		: world.FireCount() > 0 ? world.IsFighting() ? kFightTask : kFireTask
		: kNoTask;
	if (task == fTaskKind)
		return;
	if (task == kFireTask) {
		fTaskText->SetText(B_TRANSLATE("There is a fire in the tower!"));
		BString text(B_TRANSLATE("Call the fire brigade, %money%"));
		text.ReplaceFirst("%money%", money_text(world.BrigadeCost()));
		fTaskMain->SetLabel(text);
	} else if (task == kFightTask) {
		fTaskText->SetText(B_TRANSLATE("The fire is being put out."));
	} else if (task == kThreatTask) {
		fTaskText->SetText(B_TRANSLATE("Someone threatens the tower."));
		BString text(B_TRANSLATE("Pay %money%"));
		text.ReplaceFirst("%money%", money_text(world.ThreatMoney()));
		fTaskOther->SetLabel(text);
		fTaskMain->SetLabel(B_TRANSLATE("Let security search"));
	}
	const auto show = [](BView* view, bool shows) {
		if (shows && view->IsHidden(view))
			view->Show();
		else if (!shows && !view->IsHidden(view))
			view->Hide();
	};
	show(fTaskMain, task == kFireTask || task == kThreatTask);
	show(fTaskOther, task == kThreatTask);
	show(fTask, task != kNoTask);
	if (task == kFireTask || task == kThreatTask) {
		fSounds.Play(kSoundAlarm);
		// Time to think
		if (fTower->Speed() > 1)
			_SetSpeed(1);
	}
	fTaskKind = task;
}


void
TowerWindow::_TakeNews()
{
	const std::vector<News> all = fTower->TakeNews();
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	int sound = -1;
	for (const News& news : all) {
		OldNews item;
		if (!news_text(world, news, item.text))
			continue;
		item.room = news.room;
		item.person = news.person;
		fNews.push_front(item);
		switch (news.kind) {
			case kNewsStar:
			case kNewsTower:
				sound = kSoundStar;
				break;
			case kNewsQuarter:
			case kNewsTreasure:
			case kNewsWishDone:
			case kNewsJudgeHappy:
				sound = std::max(sound, (int)kSoundMoney);
				break;
			case kNewsWish:
			case kNewsJudgeComes:
			case kNewsSanta:
				sound = std::max(sound, (int)kSoundNews);
				break;
			default:
				break;
		}
	}
	fTower->UnlockWorld();
	while (fNews.size() > kMostNews)
		fNews.pop_back();
	if (sound >= 0)
		fSounds.Play(sound);
	if (!all.empty())
		_Update();
}


void
TowerWindow::_ShowNews()
{
	BPopUpMenu* const menu = new BPopUpMenu("news", false, false);
	for (const OldNews& news : fNews) {
		BMessage* const message = new BMessage(kMsgShow);
		if (news.person >= 0)
			message->AddInt32("person", news.person);
		else if (news.room >= 0)
			message->AddInt32("room", news.room);
		BMenuItem* const item = new BMenuItem(news.text, message);
		item->SetEnabled(news.person >= 0 || news.room >= 0);
		menu->AddItem(item);
	}
	if (fNews.empty()) {
		BMenuItem* const item = new BMenuItem(B_TRANSLATE("No news yet"),
			NULL);
		item->SetEnabled(false);
		menu->AddItem(item);
	}
	menu->SetTargetForItems(this);
	menu->SetAsyncAutoDestruct(true);
	const BRect frame = fNewsButton->ConvertToScreen(fNewsButton->Bounds());
	menu->Go(frame.LeftTop() - BPoint(0, 2), true, false, frame, true);
}


void
TowerWindow::_ShowMore()
{
	BPopUpMenu* const menu = new BPopUpMenu("more", false, false);
	menu->AddItem(new BMenuItem(B_TRANSLATE("New tower"),
		new BMessage(kMsgNew), 'N'));
	BMenu* const towers = new BMenu(B_TRANSLATE("Open"));
	for (const BString& name : tower_names()) {
		BMessage* const message = new BMessage(kMsgOpen);
		message->AddString("name", name);
		BMenuItem* const item = new BMenuItem(name, message);
		item->SetMarked(name == fName);
		towers->AddItem(item);
	}
	towers->SetEnabled(towers->CountItems() > 0);
	towers->SetTargetForItems(this);
	menu->AddItem(towers);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Rename" B_UTF8_ELLIPSIS),
		new BMessage(kMsgRenameTower)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Show the files"),
		new BMessage(kMsgFolder)));
	menu->AddSeparatorItem();
	BMenuItem* const sound = new BMenuItem(B_TRANSLATE("Sound"),
		new BMessage(kMsgSound));
	sound->SetMarked(fSounds.IsEnabled());
	menu->AddItem(sound);
	BMenuItem* const card = new BMenuItem(
		B_TRANSLATE("Draw with the graphics card"), new BMessage(kMsgCard));
	card->SetMarked(fUsesCard && !fTower->CardName().IsEmpty());
	// Without a card there is nothing to choose.
	card->SetEnabled(!fUsesCard || !fTower->CardName().IsEmpty());
	menu->AddItem(card);
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Help"),
		new BMessage(kMsgHelp)));
	BMenuItem* const about = new BMenuItem(
		B_TRANSLATE("About TowerUp" B_UTF8_ELLIPSIS),
		new BMessage(B_ABOUT_REQUESTED), '?');
	menu->AddItem(about);
	menu->SetTargetForItems(this);
	about->SetTarget(be_app);
	menu->SetAsyncAutoDestruct(true);
	const BRect frame = fMore->ConvertToScreen(fMore->Bounds());
	menu->Go(frame.LeftBottom() + BPoint(0, 2), true, false, frame, true);
}


void
TowerWindow::_ShowHelp()
{
	static const struct {
		const char*	title;
		const char*	text;
	} kTexts[] = {
		{ B_TRANSLATE_MARK("Begin"),
			B_TRANSLATE_MARK("Drag a lobby along the ground. Put offices "
				"and homes above it, and connect them with stairs and "
				"lifts. A lift is as high as you drag it. Drag it again to "
				"make it longer.") },
		{ B_TRANSLATE_MARK("Look around"),
			B_TRANSLATE_MARK("Drag to move, and turn the wheel to go closer "
				"or farther away. The arrow keys and the small map work "
				"too. Click a room, a lift or a person to see more, and "
				"follow someone through the day.") },
		{ B_TRANSLATE_MARK("Grow"),
			B_TRANSLATE_MARK("With enough people the tower gets a star, and "
				"there is more to build. Each star asks for something else "
				"too: the panel at the right says what. Above floor 40 the "
				"tower must be narrower, and building costs more.") },
		{ B_TRANSLATE_MARK("Keep people happy"),
			B_TRANSLATE_MARK("Nobody likes to wait for a lift. Homes and "
				"hotel rooms do not want noise beside them. Hotel rooms "
				"must be cleaned, with a service lift to get there.") },
		{ B_TRANSLATE_MARK("Energy"),
			B_TRANSLATE_MARK("Winter costs more gas, and summer more power. "
				"Solar panels on a roof help most in summer, and what is "
				"left is sold.") }
	};
	const size_t count = sizeof(kTexts) / sizeof(kTexts[0]);
	HelpText texts[count];
	for (size_t i = 0; i < count; i++) {
		texts[i].title = B_TRANSLATE_NOCOLLECT(kTexts[i].title);
		texts[i].text = B_TRANSLATE_NOCOLLECT(kTexts[i].text);
	}
	(new HelpWindow(Frame(), texts, count))->Show();
}


// #pragma mark - what is done with it


void
TowerWindow::_Pick(int room, int lift, int person)
{
	fTower->Pick(room, lift, person);
	if (room >= 0)
		fInfo->ShowRoom(room);
	else if (lift >= 0)
		fInfo->ShowLift(lift);
	else if (person >= 0)
		fInfo->ShowPerson(person);
	else
		fInfo->ShowTower();
}


// Someone or something in the news or the panel
void
TowerWindow::_GoTo(const BMessage& message)
{
	const int id = message.GetInt32("room", -1);
	const int who = message.GetInt32("person", -1);
	float x = -1;
	float floor = 0;
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Room* const room = world.FindRoom(id);
	const Person* const person = world.FindPerson(who);
	if (room != NULL) {
		x = room->x + room->Cells() / 2.0f;
		floor = room->floor + 0.5f;
	} else if (person != NULL && person->state != kOutside) {
		x = person->x;
		floor = person->floor + 0.5f;
	}
	fTower->UnlockWorld();
	if (room == NULL && person == NULL)
		return;
	if (x >= 0)
		fTower->LookAt(x, floor);
	_Pick(room != NULL ? id : -1, -1, person != NULL ? who : -1);
}


void
TowerWindow::_SetSpeed(int speed)
{
	fTower->SetSpeed(speed);
	for (int i = 0; i < 4; i++) {
		if (kSpeedSteps[i] == speed)
			fSpeeds->SetValue(i);
	}
}


void
TowerWindow::_PutToolAway()
{
	fTower->SetTool(TowerView::kLook);
	fPalette->ChooseNothing();
	fRemove->SetValue(B_CONTROL_OFF);
	fHover = "";
}


void
TowerWindow::_SetShows(int shows)
{
	fMood->SetValue(shows == kShowMood);
	fRent->SetValue(shows == kShowRent);
	fTower->SetShows((Shows)shows);
	if (shows != kShowAll) {
		fLine->SetText(shows == kShowMood
			? B_TRANSLATE("Green: they like it. Red: they do not.")
			: B_TRANSLATE("Blue: low. Green: usual. Yellow: high. Red: "
				"top."));
		fHover = fLine->Text();
	} else
		fHover = "";
}


void
TowerWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgState:
			if (!fClosing)
				_Update();
			break;

		case kMsgNews:
			_TakeNews();
			break;

		case kMsgPainterStopped:
			fTower->Join();
			// The application asks this window again, and may go now.
			if (fClosing)
				be_app->PostMessage(B_QUIT_REQUESTED);
			break;

		case kMsgPicked:
		{
			const int room = message->GetInt32("room", -1);
			const int lift = message->GetInt32("lift", -1);
			const int person = message->GetInt32("person", -1);
			if (room >= 0 || lift >= 0 || person >= 0)
				fSounds.Play(kSoundPick);
			_Pick(room, lift, person);
			break;
		}

		case kMsgShow:
			_GoTo(*message);
			break;

		case kMsgHover:
			fHover = message->GetString("text", "");
			if (!fHover.IsEmpty())
				fLine->SetText(fHover);
			break;

		case kMsgBuilt:
		{
			const int32 result = message->GetInt32("result", kBuilt);
			if (result != kBuilt) {
				fSounds.Play(kSoundNo);
				fHover = "";
				fLine->SetText(message->GetBool("removed", false)
					? B_TRANSLATE("Something else rests on this.")
					: result_text((BuildResult)result));
				fHoverUntil = system_time() + kHoverTime;
				break;
			}
			fSounds.Play(message->GetBool("removed", false) ? kSoundRemove
				: kSoundBuild);
			_Update();
			break;
		}

		case kMsgChoose:
			fRemove->SetValue(B_CONTROL_OFF);
			fTower->SetTool(message->GetBool("lift", false)
				? TowerView::kBuildLift : TowerView::kBuildRoom,
				message->GetInt32("kind", 0));
			fTower->MakeFocus();
			break;

		case kMsgToolDone:
			if (fTower->CurrentTool() == TowerView::kLook)
				_Pick(-1, -1, -1);
			_PutToolAway();
			break;

		case kMsgRemoveTool:
			if (fRemove->Value() == B_CONTROL_ON) {
				fPalette->ChooseNothing();
				fTower->SetTool(TowerView::kRemove);
				fTower->MakeFocus();
			} else
				_PutToolAway();
			break;

		case kMsgSpeed:
			_SetSpeed(kSpeedSteps[std::max((int32)0, std::min((int32)3,
				fSpeeds->Value()))]);
			break;

		case kMsgPause:
			if (fTower->Speed() > 0) {
				fSpeedBefore = fTower->Speed();
				_SetSpeed(0);
			} else
				_SetSpeed(fSpeedBefore);
			break;

		case kMsgMood:
			_SetShows(fMood->Value() == B_CONTROL_ON ? kShowMood : kShowAll);
			break;

		case kMsgRentView:
			_SetShows(fRent->Value() == B_CONTROL_ON ? kShowRent : kShowAll);
			break;

		case kMsgZoomIn:
			fTower->ZoomBy(1.5f);
			break;

		case kMsgZoomOut:
			fTower->ZoomBy(1 / 1.5f);
			break;

		case kMsgSidePanel:
			if (fSide->Value() == B_CONTROL_ON)
				fRight->Show();
			else
				fRight->Hide();
			break;

		case kMsgMore:
			_ShowMore();
			break;

		case kMsgNewsList:
			_ShowNews();
			break;

		case kMsgTaskMain:
		case kMsgTaskOther:
		{
			fTower->LockWorld();
			World& world = fTower->TheWorld();
			bool done = true;
			if (fTaskKind == kFireTask)
				done = world.CallBrigade();
			else if (fTaskKind == kThreatTask) {
				if (message->what == kMsgTaskMain)
					world.SearchThreat();
				else
					done = world.PayThreat();
			}
			fTower->UnlockWorld();
			if (!done) {
				fSounds.Play(kSoundNo);
				fLine->SetText(result_text(kNoMoney));
				fHoverUntil = system_time() + kHoverTime;
			} else if (fTaskKind == kThreatTask)
				fTask->Hide();
			_Update();
			break;
		}

		case kMsgSave:
			if (!fClosing && !_Save()) {
				fLine->SetText(B_TRANSLATE("The tower could not be saved."));
				fHoverUntil = system_time() + kHoverTime;
			}
			break;

		case kMsgNew:
			if (_Save())
				_StartNew();
			break;

		case kMsgOpen:
		{
			const BString name(message->GetString("name", ""));
			if (name != fName && _Save())
				_Open(name);
			break;
		}

		case kMsgRenameTower:
			(new NameWindow(Frame(), fName, BMessenger(this)))->Show();
			break;

		case kMsgNewName:
		{
			const BString name(message->GetString("name", ""));
			if (name.IsEmpty() || name == fName)
				break;
			const std::vector<BString> names = tower_names();
			if (std::find(names.begin(), names.end(), name) != names.end()) {
				(new BAlert("name", B_TRANSLATE("There is a tower with this "
					"name already."), B_TRANSLATE("OK")))->Go(NULL);
				break;
			}
			BPath folder;
			if (towers_folder(folder) != B_OK)
				break;
			BString before(folder.Path());
			before << "/" << fName << ".tower";
			BString leaf(name);
			leaf << ".tower";
			BEntry entry(before);
			if (!entry.Exists() || entry.Rename(leaf) == B_OK) {
				_Rename(name);
				_SaveSettings();
			}
			break;
		}

		case kMsgFolder:
		{
			BPath folder;
			entry_ref ref;
			if (_Save() && towers_folder(folder) == B_OK
				&& get_ref_for_path(folder.Path(), &ref) == B_OK) {
				be_roster->Launch(&ref);
			}
			break;
		}

		case kMsgSound:
			fSounds.SetEnabled(!fSounds.IsEnabled());
			break;

		case kMsgCard:
			fUsesCard = !fUsesCard;
			fTower->SetUseCard(fUsesCard);
			break;

		case kMsgHelp:
			_ShowHelp();
			break;

		case B_ABOUT_REQUESTED:
			be_app->PostMessage(B_ABOUT_REQUESTED);
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}
