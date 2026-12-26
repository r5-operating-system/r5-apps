/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of TowerUp: the tower, with panels of glass that float over it.
 */


#include "TowerWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Autolock.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <Entry.h>
#include <IconUtils.h>
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <StringView.h>

#include <algorithm>
#include <math.h>

#include <AccentButton.h>
#include <ChromeView.h>
#include <OverlayScrollView.h>
#include <R5Icons.h>
#include <R5IconView.h>
#include <R5UI.h>
#include <SegmentedControl.h>
#include <TextField.h>
#include <ToolButton.h>

#include "BuildPalette.h"
#include "GameSettings.h"
#include "HelpWindow.h"
#include "IconButton.h"
#include "InfoPanel.h"
#include "MapView.h"
#include "Panel.h"
#include "Texts.h"
#include "Towers.h"
#include "TowerView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TowerWindow"


using BAppearanceKit::BAccentButton;
using BAppearanceKit::BIconView;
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
	kMsgMap = 'mapp',
	kMsgTowerPage = 'towr',
	kMsgGroup = 'grup',
	kMsgMore = 'more',
	kMsgNewsList = 'nwls',
	kMsgTaskMain = 'tmai',
	kMsgTaskOther = 'toth',
	kMsgSave = 'save',
	kMsgNew = 'newt',
	kMsgOpen = 'opnt',
	kMsgRenameTower = 'rnam',
	kMsgNewName = 'nnam',
	kMsgFolder = 'fold',
	kMsgSound = 'sond',
	kMsgMusic = 'musi',
	kMsgStart = 'strt',
	kMsgContinue = 'cont',
	kMsgTowers = 'twrs',
	kMsgCard = 'card',
	kMsgHelp = 'help'
};

enum {
	kNoTask = 0,
	kFireTask,
	kFightTask,
	kThreatTask
};

// Beside the folder "towers"
static const char* const kSettings = "TowerUp/settings";
static const char* const kFields[] = { "window frame", "tower", "sound",
	"music", "card", "map", "zoom", "left", "floor" };
static const bigtime_t kSaveTime = 60 * 1000000LL;
static const bigtime_t kHoverTime = 4 * 1000000LL;
static const int kSpeedSteps[] = { 0, 1, 3, 10 };
static const size_t kMostNews = 20;
static const float kFirstZoom = 22;
// Round the panels, and between them, with a font of 12
static const float kEdge = 16;
static const float kNear = 10;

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


static void
add_shortcuts(BWindow* window)
{
	static const struct {
		char	key;
		uint32	modifiers;
		uint32	what;
	} kShortcuts[] = {
		{ 'S', 0, kMsgSave },
		{ 'N', 0, kMsgNew },
		{ 'O', 0, kMsgTowers },
		{ '+', 0, kMsgZoomIn },
		{ '=', 0, kMsgZoomIn },
		{ '-', 0, kMsgZoomOut },
		{ 'P', 0, kMsgPause },
		{ 'M', 0, kMsgMap },
		{ '?', 0, B_ABOUT_REQUESTED },
		{ '/', B_SHIFT_KEY, B_ABOUT_REQUESTED }
	};
	for (const auto& shortcut : kShortcuts) {
		window->AddShortcut(shortcut.key,
			B_COMMAND_KEY | shortcut.modifiers, new BMessage(shortcut.what));
	}
}


// #pragma mark -


TowerWindow::TowerWindow()
	:
	BWindow(BRect(0, 0, 1240, 780), "TowerUp", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fPanels(),
	fShows(),
	fGroup(-1),
	fTaskKind(kNoTask),
	fAtStart(true),
	fLastView(),
	fSounds("sounds", kSounds, kSoundCount),
	fMusic(true),
	fHeardTick(0),
	fHoverUntil(0),
	fUsesCard(true),
	fHasPictures(false),
	fClosing(false),
	fStarted(false),
	fSpeedBefore(1),
	fTurn(0),
	fSaveRunner(NULL)
{
	_MakeLayout();
	_MakePanels();

	add_shortcuts(this);
	{
		// While someone writes a name there
		BAutolock lock(fPanels[kInfoPanel]);
		add_shortcuts(fPanels[kInfoPanel]);
	}
	_LoadSettings();
	fTower->SetTitle(true);
	_UpdateStart();
}


TowerWindow::~TowerWindow()
{
	delete fSaveRunner;
}


void
TowerWindow::_MakeLayout()
{
	fTower = new TowerView();
	const float unit = be_plain_font->Size() / 12;
	fTower->SetExplicitMinSize(BSize(980 * unit, 600 * unit));
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fTower);
}


BView*
TowerWindow::_MakeFigure(int which)
{
	BGroupView* const figure = new BGroupView(B_VERTICAL, 0);
	fValues[which] = new GlassLabel("");
	fValues[which]->SetFont(be_bold_font);
	fNotes[which] = new GlassLabel("", true);
	BFont small(be_plain_font);
	small.SetSize(roundf(small.Size() * 0.92f));
	fNotes[which]->SetFont(&small);
	const float width = roundf(be_plain_font->Size()
		* (which == kStarsFigure ? 5.5f : 10.5f));
	for (BStringView* const view : { fValues[which], fNotes[which] }) {
		view->SetExplicitSize(BSize(width, B_SIZE_UNSET));
		view->SetTruncation(B_TRUNCATE_END);
		figure->GroupLayout()->AddView(view);
	}
	return figure;
}


void
TowerWindow::_MakePanels()
{
	const float unit = be_plain_font->Size() / 12;
	const auto inset = [unit](Panel* panel, float x, float y) {
		panel->Content()->SetInsets(roundf(x * unit), roundf(y * unit),
			roundf(x * unit), roundf(y * unit));
	};

	Panel* panel = fPanels[kSpeedPanel] = new Panel(this, "speed",
		B_HORIZONTAL, 0, true);
	fSpeeds = new BSegmentedControl("speed", new BMessage(kMsgSpeed));
	fSpeeds->AddSegment(B_TRANSLATE("Pause"));
	fSpeeds->AddSegment("1\xC3\x97");
	fSpeeds->AddSegment("3\xC3\x97");
	fSpeeds->AddSegment("10\xC3\x97");
	fSpeeds->SetAccentChosen(true);
	fSpeeds->SetValue(1);
	fSpeeds->SetToolTip(B_TRANSLATE("Game speed"));
	fSpeeds->SetTarget(this);
	panel->Content()->AddView(fSpeeds);
	inset(panel, 9, 8);

	panel = fPanels[kFiguresPanel] = new Panel(this, "figures",
		B_HORIZONTAL, roundf(16 * unit), true);
	for (int i = 0; i < kFigures; i++)
		panel->Content()->AddView(_MakeFigure(i));
	panel->SetPressMessage(kMsgTowerPage);
	inset(panel, 24, 7);

	panel = fPanels[kButtonsPanel] = new Panel(this, "buttons",
		B_HORIZONTAL, roundf(4 * unit), true);
	fMood = new IconButton(kIconPeople, 24, "", new BMessage(kMsgMood));
	fMood->SetToggle(true);
	fMood->SetToolTip(B_TRANSLATE("Show satisfaction"));
	fRent = new IconButton(kIconCalculator, 24, "",
		new BMessage(kMsgRentView));
	fRent->SetToggle(true);
	fRent->SetToolTip(B_TRANSLATE("Show rents"));
	fMore = new BToolButton("more", R5_GLYPH_MORE, new BMessage(kMsgMore));
	fMore->SetToolTip(B_TRANSLATE("More"));
	for (BControl* const button : { (BControl*)fMood, (BControl*)fRent,
			(BControl*)fMore }) {
		button->SetTarget(this);
		panel->Content()->AddView(button);
	}
	inset(panel, 12, 6);

	// What was clicked
	panel = fPanels[kInfoPanel] = new Panel(this, "info", B_VERTICAL,
		roundf(8 * unit), false, true);
	GlassLabel* const title = new GlassLabel("");
	title->SetFont(be_bold_font);
	title->SetTruncation(B_TRUNCATE_END);
	title->SetExplicitMinSize(BSize(20, B_SIZE_UNSET));
	title->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	BToolButton* const close = new BToolButton("close", R5_GLYPH_CROSS,
		new BMessage(kMsgCloseInfo));
	close->SetToolTip(B_TRANSLATE("Close"));
	close->SetTarget(this);
	fInfo = new InfoPanel(fTower, title);
	fInfoScroll = new BOverlayScrollView("scroll", fInfo, 0, false, true,
		B_NO_BORDER);
	BGroupView* const head = new BGroupView(B_HORIZONTAL, 4);
	head->GroupLayout()->AddView(title);
	head->GroupLayout()->AddView(close);
	panel->Content()->AddView(head, 0);
	panel->Content()->AddView(fInfoScroll, 1);
	inset(panel, 12, 10);

	// What can be built
	panel = fPanels[kCardsPanel] = new Panel(this, "cards", B_VERTICAL, 0,
		false);
	fPalette = new BuildPalette();
	panel->Content()->AddView(fPalette);
	inset(panel, 12, 12);

	panel = fPanels[kDockPanel] = new Panel(this, "dock", B_HORIZONTAL,
		roundf(2 * unit), true);
	for (int i = 0; i < BuildPalette::CountGroups(); i++) {
		BMessage* const message = new BMessage(kMsgGroup);
		message->AddInt32("group", i);
		IconButton* const button = new IconButton(kNoIcon, 0,
			BuildPalette::GroupName(i), message);
		button->SetTarget(this);
		panel->Content()->AddView(button);
		fGroups.push_back(button);
	}
	fRemove = new IconButton(kNoIcon, 0, B_TRANSLATE("Demolish"),
		new BMessage(kMsgRemoveTool));
	fRemove->SetToggle(true);
	fRemove->SetTarget(this);
	BToolSeparator* const line = new BToolSeparator();
	panel->Content()->AddView(line);
	panel->Content()->AddView(fRemove);
	inset(panel, 8, 7);

	panel = fPanels[kNewsPanel] = new Panel(this, "news", B_HORIZONTAL,
		roundf(6 * unit), true);
	fNewsButton = new IconButton(kIconLetter, 22, "",
		new BMessage(kMsgNewsList));
	fNewsButton->SetToolTip(B_TRANSLATE("News"));
	fNewsButton->SetTarget(this);
	fLine = new GlassLabel("");
	fLine->SetTruncation(B_TRUNCATE_END);
	panel->Content()->AddView(fNewsButton);
	panel->Content()->AddView(fLine);
	inset(panel, 12, 4);

	panel = fPanels[kMapPanel] = new Panel(this, "map", B_VERTICAL, 0,
		false);
	fMap = new MapView(fTower);
	panel->Content()->AddView(fMap);
	inset(panel, 8, 8);

	// A fire or a threat asks for a choice.
	panel = fPanels[kTaskPanel] = new Panel(this, "task", B_HORIZONTAL,
		roundf(10 * unit), false);
	// The same icon as over someone who is angry
	const float side = roundf(28 * unit);
	BBitmap icon(BRect(0, 0, side - 1, side - 1), B_RGBA32);
	BIconView* const warning = new BIconView("warning",
		BIconUtils::GetSystemIcon("dialog-error", &icon) == B_OK
			? &icon : NULL);
	fTaskText = new GlassLabel("");
	fTaskText->SetFont(be_bold_font);
	fTaskMain = new BAccentButton("main", "", new BMessage(kMsgTaskMain));
	fTaskOther = new BButton("other", "", new BMessage(kMsgTaskOther));
	fTaskMain->SetTarget(this);
	fTaskOther->SetTarget(this);
	panel->Content()->AddView(warning);
	panel->Content()->AddView(fTaskText);
	panel->Content()->AddView(fTaskOther);
	panel->Content()->AddView(fTaskMain);
	inset(panel, 14, 10);

	// The start screen: under the name of the game
	panel = fPanels[kStartPanel] = new Panel(this, "start", B_VERTICAL,
		roundf(8 * unit), false);
	fContinue = new BAccentButton("continue", "",
		new BMessage(kMsgContinue));
	fStartNote = new GlassLabel("", true);
	fStartNote->SetAlignment(B_ALIGN_CENTER);
	fNewTower = new BButton("new", B_TRANSLATE("New tower"),
		new BMessage(kMsgNew));
	fOpenTower = new BButton("open",
		B_TRANSLATE("Open tower" B_UTF8_ELLIPSIS), new BMessage(kMsgTowers));
	BButton* const quit = new BButton("quit", B_TRANSLATE("Quit"),
		new BMessage(B_QUIT_REQUESTED));
	const float wide = roundf(300 * unit);
	panel->Content()->AddView(fContinue);
	panel->Content()->AddView(fStartNote);
	for (BButton* const button : { (BButton*)fContinue, fNewTower,
			fOpenTower, quit }) {
		button->SetTarget(this);
		button->SetExplicitSize(BSize(wide,
			fNewTower->PreferredSize().height));
		if (button != fContinue)
			panel->Content()->AddView(button);
	}
	inset(panel, 16, 16);

	for (int i = 0; i < kPanels; i++) {
		fShows[i] = i != kInfoPanel && i != kCardsPanel && i != kTaskPanel;
	}
}


// #pragma mark - the panels


// Where the bar, the map and the cards are on the screen, from their sizes.
// Each goes beside the map, or lies above the other when the window is narrow.
void
TowerWindow::_PlaceLower(const BSize* sizes, BPoint* places)
{
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kEdge * unit);
	const float near = roundf(kNear * unit);
	const BRect area = ConvertToScreen(Bounds()).InsetByCopy(gap, gap);
	const auto middle = [&area](const BSize& size) {
		return roundf((area.left + area.right - size.width) / 2);
	};

	const BSize& map = sizes[kMapPanel];
	const BSize& dock = sizes[kDockPanel];
	const BSize& cards = sizes[kCardsPanel];
	const float dockTop = area.bottom - dock.height;
	const float beside = fShows[kMapPanel]
		? area.right - map.width - near : area.right;
	places[kMapPanel] = area.RightBottom() - BPoint(map.width, map.height);
	places[kDockPanel] = BPoint(std::min(middle(dock), beside - dock.width),
		dockTop);
	if (places[kDockPanel].x < area.left) {
		places[kDockPanel].x = std::max(area.left, middle(dock));
		if (fShows[kMapPanel])
			places[kMapPanel].y = dockTop - near - map.height;
	}
	places[kCardsPanel] = BPoint(std::min(middle(cards),
		beside - cards.width), dockTop - near - cards.height);
	if (places[kCardsPanel].x < area.left) {
		places[kCardsPanel].x = std::max(area.left, middle(cards));
		if (fShows[kMapPanel]) {
			places[kCardsPanel].y = places[kMapPanel].y - near
				- cards.height;
		}
	}
}


void
TowerWindow::_PlacePanels()
{
	if (!fStarted || fClosing)
		return;
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kEdge * unit);
	const float near = roundf(kNear * unit);
	const BRect area = ConvertToScreen(Bounds()).InsetByCopy(gap, gap);
	BSize sizes[kPanels];
	BPoint places[kPanels];
	bool newsAbove = false;
	for (int i = 0; i < kPanels; i++) {
		BAutolock lock(fPanels[i]);
		BSize most = area.Size();
		if (i == kInfoPanel) {
			fInfoScroll->SetExplicitMinSize(BSize(B_SIZE_UNSET, 60));
			fInfoScroll->SetExplicitPreferredSize(BSize(
				fInfo->PreferredSize().width, fInfo->PreferredSize().height));
		}
		sizes[i] = fPanels[i]->WantedSize(most);
	}
	_PlaceLower(sizes, places);
	{
		// The last message goes to the left of the bar, or above it when the
		// text is longer.
		BAutolock lock(fPanels[kNewsPanel]);
		const float around = 60 * unit;
		const float beside = places[kDockPanel].x - near - area.left - around;
		const float wanted = ceilf(fLine->StringWidth(fLine->Text())) + 4;
		newsAbove = fShows[kCardsPanel] || wanted > beside;
		const float right = fShows[kInfoPanel]
			? sizes[kInfoPanel].width + near : 0;
		const float room = newsAbove ? area.Width() - around - right : beside;
		fLine->SetExplicitSize(BSize(std::max(40 * unit,
			std::min(room, wanted)), B_SIZE_UNSET));
		sizes[kNewsPanel] = fPanels[kNewsPanel]->WantedSize(area.Size());
	}
	const auto middle = [&area](const BSize& size) {
		return roundf((area.left + area.right - size.width) / 2);
	};

	places[kSpeedPanel] = area.LeftTop();
	places[kButtonsPanel] = BPoint(area.right - sizes[kButtonsPanel].width,
		area.top);
	places[kFiguresPanel] = BPoint(std::max(middle(sizes[kFiguresPanel]),
		area.left + sizes[kSpeedPanel].width + near), area.top);
	const float under = area.top + sizes[kFiguresPanel].height + near;
	places[kTaskPanel] = BPoint(middle(sizes[kTaskPanel]), under);
	places[kNewsPanel] = BPoint(area.left,
		area.bottom - sizes[kNewsPanel].height);

	if (newsAbove) {
		// Above everything that is at the lower edge
		float top = area.bottom - sizes[kDockPanel].height;
		if (fShows[kCardsPanel])
			top = places[kCardsPanel].y;
		if (fShows[kMapPanel] && area.left + sizes[kNewsPanel].width + near
				> places[kMapPanel].x) {
			top = std::min(top, places[kMapPanel].y);
		}
		places[kNewsPanel].y = top - near - sizes[kNewsPanel].height;
	}

	const ::Frame title = Scene::TitlePlace(fTower->Bounds().IntegerWidth() + 1,
		fTower->Bounds().IntegerHeight() + 1);
	const BPoint start = fTower->ConvertToScreen(BPoint(title.left,
		title.bottom)) + BPoint(0, gap);
	places[kStartPanel] = BPoint(start.x, std::max(area.top,
		std::min(start.y, area.bottom - sizes[kStartPanel].height)));

	const float low = fShows[kMapPanel] ? places[kMapPanel].y - near
		: area.bottom;
	BSize& info = sizes[kInfoPanel];
	info.height = std::min(info.height, std::max(120.0f, low - under));
	places[kInfoPanel] = BPoint(area.right - info.width, under);

	for (int i = 0; i < kPanels; i++) {
		BAutolock lock(fPanels[i]);
		fPanels[i]->Place(places[i], sizes[i]);
	}
}


void
TowerWindow::_ShowPanel(int which, bool shows)
{
	if (fShows[which] == shows)
		return;
	fShows[which] = shows;
	if (!fStarted || fClosing || fAtStart)
		return;
	_PlacePanels();
	if (shows)
		fPanels[which]->Show();
	else
		fPanels[which]->Hide();
	if (which == kInfoPanel)
		_TakeKeys();
}


// The panel with text fields became the active window when it was shown.
void
TowerWindow::_TakeKeys()
{
	{
		// First the server must know that it is there.
		BAutolock lock(fPanels[kInfoPanel]);
		fPanels[kInfoPanel]->Sync();
	}
	Activate();
	fTower->MakeFocus();
}


void
TowerWindow::_UpdatePanels(const bool* before)
{
	if (!fStarted || fClosing)
		return;
	_PlacePanels();
	for (int i = 0; i < kPanels; i++) {
		if (_IsShown(i) && !before[i])
			fPanels[i]->Show();
		else if (!_IsShown(i) && before[i])
			fPanels[i]->Hide();
	}
}


// #pragma mark - the start screen


void
TowerWindow::_ShowStart()
{
	if (fAtStart || !_Save())
		return;
	_PutToolAway();
	bool before[kPanels];
	for (int i = 0; i < kPanels; i++)
		before[i] = _IsShown(i);
	fLastView = fTower->Looks();
	fAtStart = true;
	fTower->SetTitle(true);
	fTower->SetSpeed(1);
	fTower->SetShows(kShowAll);
	fNews.clear();
	SetTitle("TowerUp");
	_UpdateStart();
	_UpdatePanels(before);
	_TakeKeys();
}


// A tower of the player is there.
void
TowerWindow::_LeaveStart()
{
	if (!fAtStart)
		return;
	bool before[kPanels];
	for (int i = 0; i < kPanels; i++)
		before[i] = _IsShown(i);
	fTower->SetTitle(false);
	_SetSpeed(1);
	_SetShows(kShowAll);
	// Last: until here nothing else shows a panel.
	fAtStart = false;
	_UpdatePanels(before);
	_TakeKeys();
}


void
TowerWindow::_UpdateStart()
{
	const std::vector<BString> names = tower_names();
	if (std::find(names.begin(), names.end(), fName) == names.end()) {
		// Nothing was built in it, or it was taken away.
		fName = last_tower_name();
		fLastView = View();
	}
	const bool any = !fName.IsEmpty();
	BString note;
	if (any) {
		std::string data;
		World world;
		if (load_tower(fName, data) == B_OK && world.Load(data)) {
			note = B_TRANSLATE("%number% people");
			note.ReplaceFirst("%number%", number_text(world.Population()));
			note.Prepend(" \xC2\xB7 ");
			note.Prepend(stars_text(std::min(5, world.Stars())));
		}
	}
	BString label(B_TRANSLATE("Continue with %name%"));
	label.ReplaceFirst("%name%", fName);
	BAutolock lock(fPanels[kStartPanel]);
	fContinue->SetLabel(label);
	if (fContinue->IsHidden(fContinue) == any) {
		if (any)
			fContinue->Show();
		else
			fContinue->Hide();
	}
	fStartNote->SetText(note);
	if (fStartNote->IsHidden(fStartNote) != note.IsEmpty()) {
		if (note.IsEmpty())
			fStartNote->Hide();
		else
			fStartNote->Show();
	}
	fOpenTower->SetEnabled(!names.empty());
}


BMenu*
TowerWindow::_MakeTowersMenu()
{
	BMenu* const towers = new BMenu(B_TRANSLATE("Open tower"));
	for (const BString& name : tower_names()) {
		BMessage* const message = new BMessage(kMsgOpen);
		message->AddString("name", name);
		BMenuItem* const item = new BMenuItem(name, message);
		item->SetMarked(name == fName && !fAtStart);
		towers->AddItem(item);
	}
	towers->SetEnabled(towers->CountItems() > 0);
	towers->SetTargetForItems(this);
	return towers;
}


void
TowerWindow::_ShowTowers()
{
	BPopUpMenu* const menu = new BPopUpMenu("towers", false, false);
	BMenu* const towers = _MakeTowersMenu();
	while (BMenuItem* const item = towers->RemoveItem((int32)0))
		menu->AddItem(item);
	delete towers;
	if (menu->CountItems() == 0) {
		delete menu;
		return;
	}
	menu->SetTargetForItems(this);
	menu->SetAsyncAutoDestruct(true);
	const BRect frame = fAtStart ? _ScreenFrame(kStartPanel, fOpenTower)
		: _ScreenFrame(kButtonsPanel, fMore);
	menu->Go(frame.LeftBottom() + BPoint(0, 2), true, false, frame, true);
}


void
TowerWindow::_UpdateSound()
{
	if (IsMinimized() || (!fMusic && !fSounds.IsEnabled())) {
		fSpeaker.BeQuiet();
		return;
	}
	const BSize size = fTower->PixelSize();
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Atmosphere what = listen(world, fTower->Looks(), (int)size.width,
		(int)size.height, fAtStart, fHeardTick);
	fHeardTick = world.Now();
	fTower->UnlockWorld();
	// While the time stands still, so does the city.
	fSpeaker.Play(what, fMusic, fSounds.IsEnabled() && fTower->Speed() > 0);
}


void
TowerWindow::_EndPanels()
{
	for (int i = 0; i < kPanels; i++) {
		if (fPanels[i] != NULL && fPanels[i]->Lock())
			fPanels[i]->End();
		fPanels[i] = NULL;
	}
}


// The cards of a group; -1 puts them away.
void
TowerWindow::_ShowGroup(int group)
{
	fGroup = group;
	if (group >= 0) {
		BAutolock lock(fPanels[kCardsPanel]);
		fPalette->ShowGroup(group);
	}
	{
		BAutolock lock(fPanels[kDockPanel]);
		for (int i = 0; i < (int)fGroups.size(); i++)
			fGroups[i]->SetValue(i == group);
	}
	_ShowPanel(kCardsPanel, group >= 0);
	_PlacePanels();
}


void
TowerWindow::FrameMoved(BPoint where)
{
	BWindow::FrameMoved(where);
	_PlacePanels();
}


void
TowerWindow::FrameResized(float width, float height)
{
	BWindow::FrameResized(width, height);
	_PlacePanels();
}


void
TowerWindow::ScreenChanged(BRect frame, color_space space)
{
	BWindow::ScreenChanged(frame, space);
	// Another scale needs other pictures.
	fHasPictures = false;
	_PlacePanels();
}


void
TowerWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	// Keys that a panel passes on
	if (message->what == B_KEY_DOWN && handler == this)
		handler = fTower;
	const int8 byte = message->GetInt8("byte", 0);
	if (message->what == B_KEY_DOWN && handler == fTower && fAtStart
		&& byte == B_ENTER) {
		// The first button
		PostMessage(fName.IsEmpty() ? kMsgNew : kMsgContinue);
		return;
	}
	if (message->what == B_KEY_DOWN && handler == fTower
		&& byte == B_SPACE) {
		if (message->GetInt32("be:key_repeat", 0) == 0)
			PostMessage(kMsgPause);
		return;
	}
	BWindow::DispatchMessage(message, handler);
}


void
TowerWindow::Show()
{
	BWindow::Show();
	if (fStarted || IsHidden())
		return;
	if (Lock()) {
		fStarted = true;
		fTower->MakeFocus();
		_PlacePanels();
		for (int i = 0; i < kPanels; i++) {
			// Every panel must run; those with nothing to show stay hidden.
			if (!_IsShown(i))
				fPanels[i]->Hide();
			fPanels[i]->Show();
		}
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
	_UpdateSound();
}


bool
TowerWindow::QuitRequested()
{
	if (!fClosing) {
		if (!_Save()) {
			BAlert* const alert = new BAlert("save",
				B_TRANSLATE("The tower could not be saved. If you quit now, "
					"you lose everything since the last save."),
				B_TRANSLATE("Keep playing"), B_TRANSLATE("Quit"), NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			if (alert->Go() == 0)
				return false;
		}
		fClosing = true;
		fSpeaker.BeQuiet();
		if (!_SaveSettings()) {
			BAlert* const alert = new BAlert("settings", B_TRANSLATE("The "
				"settings of TowerUp could not be saved."),
				B_TRANSLATE("OK"), NULL, NULL, B_WIDTH_AS_USUAL,
				B_WARNING_ALERT);
			alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
			alert->Go();
		}
		delete fSaveRunner;
		fSaveRunner = NULL;
	}
	// A card that draws may need this window until its thread has stopped:
	// it says so with kMsgPainterStopped, and that closes the window.
	if (!fTower->IsRunning()) {
		_EndPanels();
		return true;
	}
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
	fMusic = settings.GetBool("music", true);
	fUsesCard = settings.GetBool("card", true);
	fTower->SetUseCard(fUsesCard);
	fShows[kMapPanel] = settings.GetBool("map", true);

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

	// The start screen offers it.
	fName = settings.GetString("tower", "");
	const View view = { settings.GetFloat("zoom", 0),
		settings.GetFloat("left", 0), settings.GetFloat("floor", 0) };
	if (view.zoom > 0)
		fLastView = view;
}


bool
TowerWindow::_SaveSettings()
{
	// Makes the folder that they are in
	BPath folder;
	if (towers_folder(folder) != B_OK)
		return false;
	BMessage settings;
	settings.AddRect("window frame", Frame());
	settings.AddString("tower", fName);
	settings.AddBool("sound", fSounds.IsEnabled());
	settings.AddBool("music", fMusic);
	settings.AddBool("card", fUsesCard);
	settings.AddBool("map", fShows[kMapPanel]);
	const View view = fAtStart ? fLastView : fTower->Looks();
	settings.AddFloat("zoom", view.zoom);
	settings.AddFloat("left", view.x);
	settings.AddFloat("floor", view.floor);
	return save_game_settings(kSettings, settings, kFields,
		sizeof(kFields) / sizeof(kFields[0])) == B_OK;
}


bool
TowerWindow::_Save()
{
	if (fAtStart)
		return true;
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


bool
TowerWindow::_Open(const BString& name)
{
	std::string data;
	World* const world = new World();
	if (load_tower(name, data) != B_OK || !world->Load(data)) {
		delete world;
		BString text(B_TRANSLATE("The tower %name% can't be opened. Its file "
			"was not changed."));
		text.ReplaceFirst("%name%", name);
		BAlert* const alert = new BAlert("open", text, B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
		alert->Go(NULL);
		return false;
	}
	// Where it was left, if that is known
	const View view = fAtStart && name == fName && fLastView.zoom > 0
		? fLastView : _FirstView();
	fTower->SetWorld(world);
	_LeaveStart();
	fTower->Jump(view);
	_Rename(name);
	fNews.clear();
	_Pick(-1, -1, -1);
	_PutToolAway();
	return true;
}


// The street, with room below it for all that is at the lower edge
View
TowerWindow::_FirstView()
{
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kEdge * unit);
	const BSize most = Bounds().InsetByCopy(gap, gap).Size();
	BSize sizes[kPanels];
	for (const int which : { kDockPanel, kCardsPanel, kMapPanel }) {
		BAutolock lock(fPanels[which]);
		if (which == kCardsPanel)
			fPalette->ShowGroup(0);
		sizes[which] = fPanels[which]->WantedSize(most);
		if (which == kCardsPanel && fGroup > 0)
			fPalette->ShowGroup(fGroup);
	}
	BPoint places[kPanels];
	_PlaceLower(sizes, places);
	// With some ground above the cards, and in a low window some sky
	const float below = std::min(Bounds().Height() * 0.75f,
		ConvertToScreen(Bounds()).bottom - places[kCardsPanel].y + 24 * unit);
	const float scale = fTower->PixelSize().height
		/ (fTower->Bounds().Height() + 1);
	const float deep = below * scale / kFirstZoom / kFloorMeters;
	const View view = { kFirstZoom, 88, -deep };
	return view;
}


void
TowerWindow::_StartNew()
{
	const BString name = new_tower_name();
	fTower->SetWorld(new World((uint32_t)system_time()));
	_LeaveStart();
	fTower->Jump(_FirstView());
	_Rename(name);
	fNews.clear();
	_Pick(-1, -1, -1);
	_ShowTowerPage();
	_PutToolAway();
	_SetSpeed(1);
}


// #pragma mark - the texts


void
TowerWindow::_Update()
{
	if (fClosing || fAtStart)
		return;
	BString values[kFigures];
	BString notes[kFigures];
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	values[kTimeFigure] = time_text(world.Minute());
	values[kTimeFigure] << " \xC2\xB7 " << (world.IsWeekend()
		? B_TRANSLATE("Weekend") : B_TRANSLATE("Workday"));
	notes[kTimeFigure] = day_text(world);
	values[kMoneyFigure] = money_text(world.Money());
	notes[kMoneyFigure] = B_TRANSLATE("This season %money%");
	notes[kMoneyFigure].ReplaceFirst("%money%",
		money_text(world.ThisQuarter().Total()));
	values[kPeopleFigure] = B_TRANSLATE("%number% people");
	values[kPeopleFigure].ReplaceFirst("%number%",
		number_text(world.Population()));
	if (world.Stars() < 6) {
		notes[kPeopleFigure] = B_TRANSLATE("Next star at %number%");
		notes[kPeopleFigure].ReplaceFirst("%number%",
			number_text(world.PeopleFor(world.Stars() + 1)));
	} else
		notes[kPeopleFigure] = B_TRANSLATE("A true Tower");
	const int stars = std::min(5, world.Stars());
	values[kStarsFigure] = stars_text(stars);
	notes[kStarsFigure] = weather_name(world.TheWeather());
	const int task = world.IsThreatened() ? kThreatTask
		: world.FireCount() > 0 ? world.IsFighting() ? kFightTask : kFireTask
		: kNoTask;
	const int money = task == kThreatTask ? world.ThreatMoney()
		: task == kFireTask ? world.BrigadeCost() : 0;
	fTower->UnlockWorld();

	{
		BAutolock lock(fPanels[kFiguresPanel]);
		for (int i = 0; i < kFigures; i++) {
			if (values[i] != fValues[i]->Text())
				fValues[i]->SetText(values[i]);
			if (notes[i] != fNotes[i]->Text())
				fNotes[i]->SetText(notes[i]);
		}
	}
	_UpdateTask(task, money);

	// What it costs, or the last news
	if (!fHover.IsEmpty())
		_SetLine(fHover);
	else if (system_time() >= fHoverUntil) {
		_SetLine(fNews.empty()
			? BString(B_TRANSLATE("Pick something to build."))
			: fNews.front().text);
	}

	{
		BAutolock lock(fPanels[kCardsPanel]);
		fPalette->SetStars(stars);
		if (!fHasPictures && fTower->Pictures() != NULL) {
			fHasPictures = true;
			float scale = 1;
			if (r5_window_scale(this, &scale) != B_OK || scale <= 0)
				scale = 1;
			fTower->LockWorld();
			fPalette->SetPictures(*fTower->Pictures(), scale);
			fTower->UnlockWorld();
		}
	}
	if (fShows[kInfoPanel]) {
		BAutolock lock(fPanels[kInfoPanel]);
		fInfo->Refresh();
	}
	if (fShows[kMapPanel] && fTurn++ % 2 == 0) {
		BAutolock lock(fPanels[kMapPanel]);
		fMap->Refresh();
	}
}


void
TowerWindow::_SetLine(const BString& text)
{
	{
		BAutolock lock(fPanels[kNewsPanel]);
		if (text == fLine->Text())
			return;
		fLine->SetText(text);
	}
	_PlacePanels();
}


// A fire or a threat asks for a choice.
void
TowerWindow::_UpdateTask(int task, int money)
{
	if (task == fTaskKind)
		return;
	fTaskKind = task;
	if (task == kNoTask) {
		_ShowPanel(kTaskPanel, false);
		return;
	}
	{
		BAutolock lock(fPanels[kTaskPanel]);
		BString text;
		if (task == kFireTask) {
			fTaskText->SetText(B_TRANSLATE("Fire in the tower!"));
			text = B_TRANSLATE("Call the fire department, %money%");
			text.ReplaceFirst("%money%", money_text(money));
			fTaskMain->SetLabel(text);
		} else if (task == kFightTask) {
			fTaskText->SetText(B_TRANSLATE("The fire is being put out."));
		} else {
			fTaskText->SetText(B_TRANSLATE("Bomb threat!"));
			text = B_TRANSLATE("Pay %money%");
			text.ReplaceFirst("%money%", money_text(money));
			fTaskOther->SetLabel(text);
			fTaskMain->SetLabel(B_TRANSLATE("Search for the bomb"));
		}
		const auto show = [](BView* view, bool shows) {
			if (shows && view->IsHidden(view))
				view->Show();
			else if (!shows && !view->IsHidden(view))
				view->Hide();
		};
		show(fTaskMain, task != kFightTask);
		show(fTaskOther, task == kThreatTask);
	}
	_ShowPanel(kTaskPanel, true);
	_PlacePanels();
	if (task != kFightTask) {
		fSounds.Play(kSoundAlarm);
		// Time to think
		if (fTower->Speed() > 1)
			_SetSpeed(1);
	}
}


void
TowerWindow::_TakeNews()
{
	const std::vector<News> all = fTower->TakeNews();
	if (fAtStart)
		return;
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


// Where a button of a panel is
BRect
TowerWindow::_ScreenFrame(int panel, BView* view)
{
	BAutolock lock(fPanels[panel]);
	return view->ConvertToScreen(view->Bounds());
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
	const BRect frame = _ScreenFrame(kNewsPanel, fNewsButton);
	menu->Go(frame.LeftTop() - BPoint(0, 2), true, false, frame, true);
}


void
TowerWindow::_ShowMore()
{
	BPopUpMenu* const menu = new BPopUpMenu("more", false, false);
	menu->AddItem(new BMenuItem(B_TRANSLATE("New tower"),
		new BMessage(kMsgNew), 'N'));
	menu->AddItem(_MakeTowersMenu());
	menu->AddItem(new BMenuItem(B_TRANSLATE("Rename" B_UTF8_ELLIPSIS),
		new BMessage(kMsgRenameTower)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Show files"),
		new BMessage(kMsgFolder)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Start screen"),
		new BMessage(kMsgStart)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Zoom in"),
		new BMessage(kMsgZoomIn), '+'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Zoom out"),
		new BMessage(kMsgZoomOut), '-'));
	BMenuItem* const map = new BMenuItem(B_TRANSLATE("Map"),
		new BMessage(kMsgMap), 'M');
	map->SetMarked(fShows[kMapPanel]);
	menu->AddItem(map);
	menu->AddSeparatorItem();
	BMenuItem* const music = new BMenuItem(B_TRANSLATE("Music"),
		new BMessage(kMsgMusic));
	music->SetMarked(fMusic);
	menu->AddItem(music);
	BMenuItem* const sound = new BMenuItem(B_TRANSLATE("Sound"),
		new BMessage(kMsgSound));
	sound->SetMarked(fSounds.IsEnabled());
	menu->AddItem(sound);
	BMenuItem* const card = new BMenuItem(
		B_TRANSLATE("Use graphics card"), new BMessage(kMsgCard));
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
	const BRect frame = _ScreenFrame(kButtonsPanel, fMore);
	menu->Go(frame.LeftBottom() + BPoint(0, 2), true, false, frame, true);
}


void
TowerWindow::_ShowHelp()
{
	static const struct {
		const char*	title;
		const char*	text;
	} kTexts[] = {
		{ B_TRANSLATE_MARK("Start building"),
			B_TRANSLATE_MARK("Start with a lobby on the street. Build offices "
				"and condos above it, and connect the floors with stairs and "
				"elevators. Drag an elevator up as far as you want it to go. "
				"You can always extend it later.") },
		{ B_TRANSLATE_MARK("Look around"),
			B_TRANSLATE_MARK("Drag to move around and use the wheel to zoom. "
				"The arrow keys and the map work too. Click a room, an "
				"elevator or a person to find out more. You can even follow "
				"someone through the day.") },
		{ B_TRANSLATE_MARK("Earn stars"),
			B_TRANSLATE_MARK("More people means more stars, and every star "
				"unlocks new things to build. Most stars also need something "
				"special: click the figures at the top to see what. Above "
				"floor 40 the tower gets narrower and building costs more.") },
		{ B_TRANSLATE_MARK("Keep everyone happy"),
			B_TRANSLATE_MARK("Nobody likes waiting for an elevator. Keep "
				"noisy places away from condos and hotel rooms. Housekeeping "
				"cleans the hotel rooms, and needs a service elevator to "
				"reach them.") },
		{ B_TRANSLATE_MARK("Energy"),
			B_TRANSLATE_MARK("You pay more for gas in winter and more for "
				"power in summer. Solar panels make the most power in summer, "
				"and you sell what you don't use.") }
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
	bool shows = true;
	{
		BAutolock lock(fPanels[kInfoPanel]);
		if (room >= 0)
			fInfo->ShowRoom(room);
		else if (lift >= 0)
			fInfo->ShowLift(lift);
		else if (person >= 0)
			fInfo->ShowPerson(person);
		else {
			// A click beside everything leaves the page of the tower.
			shows = fShows[kInfoPanel] && fInfo->ShowsTower();
		}
	}
	_ShowPanel(kInfoPanel, shows);
}


void
TowerWindow::_ShowTowerPage()
{
	fTower->Pick(-1, -1, -1);
	{
		BAutolock lock(fPanels[kInfoPanel]);
		fInfo->ShowTower();
	}
	_ShowPanel(kInfoPanel, true);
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
	BAutolock lock(fPanels[kSpeedPanel]);
	for (int i = 0; i < 4; i++) {
		if (kSpeedSteps[i] == speed)
			fSpeeds->SetValue(i);
	}
}


void
TowerWindow::_PutToolAway()
{
	fTower->SetTool(TowerView::kLook);
	_ChooseNothing();
	fHover = "";
}


void
TowerWindow::_ChooseNothing()
{
	{
		BAutolock lock(fPanels[kCardsPanel]);
		fPalette->ChooseNothing();
	}
	BAutolock lock(fPanels[kDockPanel]);
	fRemove->SetValue(B_CONTROL_OFF);
}


void
TowerWindow::_SetShows(int shows)
{
	{
		BAutolock lock(fPanels[kButtonsPanel]);
		fMood->SetValue(shows == kShowMood);
		fRent->SetValue(shows == kShowRent);
	}
	fTower->SetShows((Shows)shows);
	fHover = shows == kShowMood
		? B_TRANSLATE("Green: happy. Red: unhappy.")
		: shows == kShowRent
			? B_TRANSLATE("Blue: low. Green: normal. Yellow: high. Red: very "
				"high.")
			: "";
	_Update();
}


bool
TowerWindow::_IsOn(int panel, BControl* control)
{
	BAutolock lock(fPanels[panel]);
	return control->Value() == B_CONTROL_ON;
}


void
TowerWindow::MessageReceived(BMessage* message)
{
	if (fPanels[0] == NULL) {
		// The panels are gone, and this window goes next.
		BWindow::MessageReceived(message);
		return;
	}
	if (fAtStart) {
		// Keys that belong to a tower
		switch (message->what) {
			case kMsgPause:
			case kMsgZoomIn:
			case kMsgZoomOut:
			case kMsgMap:
			case kMsgSave:
				return;
		}
	}
	switch (message->what) {
		case kMsgState:
			if (!fClosing) {
				_Update();
				_UpdateSound();
			}
			break;

		case kMsgNews:
			_TakeNews();
			break;

		case kMsgPainterStopped:
			fTower->Join();
			// The application asks this window again, and may go now.
			if (fClosing) {
				_EndPanels();
				be_app->PostMessage(B_QUIT_REQUESTED);
			}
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
				_SetLine(fHover);
			break;

		case kMsgBuilt:
		{
			const int32 result = message->GetInt32("result", kBuilt);
			if (result != kBuilt) {
				fSounds.Play(kSoundNo);
				fHover = "";
				_SetLine(message->GetBool("removed", false)
					? BString(B_TRANSLATE("You can't demolish this. Another "
						"floor depends on it."))
					: BString(result_text((BuildResult)result)));
				fHoverUntil = system_time() + kHoverTime;
				break;
			}
			fSounds.Play(message->GetBool("removed", false) ? kSoundRemove
				: kSoundBuild);
			_Update();
			break;
		}

		case kMsgChoose:
		{
			BAutolock lock(fPanels[kDockPanel]);
			fRemove->SetValue(B_CONTROL_OFF);
			lock.Unlock();
			fTower->SetTool(message->GetBool("lift", false)
				? TowerView::kBuildLift : TowerView::kBuildRoom,
				message->GetInt32("kind", 0));
			break;
		}

		case kMsgGroup:
		{
			const int32 group = message->GetInt32("group", -1);
			_PutToolAway();
			_ShowGroup(group == fGroup ? -1 : group);
			break;
		}

		case kMsgTowerPage:
		{
			BAutolock lock(fPanels[kInfoPanel]);
			const bool open = fShows[kInfoPanel] && fInfo->ShowsTower();
			lock.Unlock();
			if (open)
				_ShowPanel(kInfoPanel, false);
			else
				_ShowTowerPage();
			break;
		}

		case kMsgCloseInfo:
			fTower->Pick(-1, -1, -1);
			_ShowPanel(kInfoPanel, false);
			break;

		case kMsgPanelDone:
			Activate();
			break;

		case kMsgPanelSized:
			_PlacePanels();
			break;

		case kMsgToolDone:
			// Esc: first the tool, then the cards, then the page
			if (fTower->CurrentTool() != TowerView::kLook)
				_PutToolAway();
			else if (fGroup >= 0)
				_ShowGroup(-1);
			else {
				fTower->Pick(-1, -1, -1);
				_ShowPanel(kInfoPanel, false);
			}
			break;

		case kMsgRemoveTool:
			if (_IsOn(kDockPanel, fRemove)) {
				_ShowGroup(-1);
				BAutolock lock(fPanels[kCardsPanel]);
				fPalette->ChooseNothing();
				lock.Unlock();
				fTower->SetTool(TowerView::kRemove);
			} else
				_PutToolAway();
			break;

		case kMsgSpeed:
		{
			BAutolock lock(fPanels[kSpeedPanel]);
			const int32 step = std::max((int32)0, std::min((int32)3,
				fSpeeds->Value()));
			lock.Unlock();
			fTower->SetSpeed(kSpeedSteps[step]);
			break;
		}

		case kMsgPause:
			if (fTower->Speed() > 0) {
				fSpeedBefore = fTower->Speed();
				_SetSpeed(0);
			} else
				_SetSpeed(fSpeedBefore);
			break;

		case kMsgMood:
			_SetShows(_IsOn(kButtonsPanel, fMood) ? kShowMood : kShowAll);
			break;

		case kMsgRentView:
			_SetShows(_IsOn(kButtonsPanel, fRent) ? kShowRent : kShowAll);
			break;

		case kMsgZoomIn:
			fTower->ZoomBy(1.5f);
			break;

		case kMsgZoomOut:
			fTower->ZoomBy(1 / 1.5f);
			break;

		case kMsgMap:
			_ShowPanel(kMapPanel, !fShows[kMapPanel]);
			_PlacePanels();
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
				_SetLine(result_text(kNoMoney));
				fHoverUntil = system_time() + kHoverTime;
			}
			_Update();
			break;
		}

		case kMsgSave:
			if (!fClosing && !_Save()) {
				_SetLine(B_TRANSLATE("The tower could not be saved."));
				fHoverUntil = system_time() + kHoverTime;
			} else if (!fClosing && !_SaveSettings()) {
				_SetLine(B_TRANSLATE("The settings of TowerUp could not be "
					"saved."));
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
			if ((fAtStart || name != fName) && _Save())
				_Open(name);
			break;
		}

		case kMsgContinue:
			if (fAtStart)
				_Open(fName);
			break;

		case kMsgStart:
			_ShowStart();
			break;

		case kMsgTowers:
			_ShowTowers();
			break;

		case kMsgMusic:
			fMusic = !fMusic;
			_UpdateSound();
			break;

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
				(new BAlert("name", B_TRANSLATE("You already have a tower "
					"with this name."), B_TRANSLATE("OK")))->Go(NULL);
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
				PostMessage(kMsgSave);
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
			_UpdateSound();
			break;

		case kMsgCard:
			fUsesCard = !fUsesCard;
			fTower->SetUseCard(fUsesCard);
			break;

		case kMsgHelp:
			_ShowHelp();
			break;

		case B_COLORS_UPDATED:
		{
			BWindow::MessageReceived(message);
			BAutolock lock(fPanels[kMapPanel]);
			if (lock.IsLocked())
				fMap->Invalidate();
			break;
		}

		case B_ABOUT_REQUESTED:
			be_app->PostMessage(B_ABOUT_REQUESTED);
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}
