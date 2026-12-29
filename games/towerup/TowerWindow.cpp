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
#include <FilePanel.h>
#include <Invoker.h>
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <StringFormat.h>
#include <StringView.h>

#include <algorithm>
#include <math.h>
#include <memory>
#include <stdlib.h>

#include <AccentButton.h>
#include <ChromeView.h>
#include <OverlayScrollView.h>
#include <R5Icons.h>
#include <R5Storage.h>
#include <R5UI.h>
#include <SegmentedControl.h>
#include <TextField.h>
#include <Themes.h>
#include <ToolButton.h>

#include "BuildPalette.h"
#include "FrameCorners.h"
#include "GameSettings.h"
#include "GlassTiles.h"
#include "HelpWindow.h"
#include "IconButton.h"
#include "InfoPanel.h"
#include "MapView.h"
#include "NewTowerView.h"
#include "Panel.h"
#include "PhotoView.h"
#include "PlayPanels.h"
#include "PlayTexts.h"
#include "SettingsView.h"
#include "SpeedControl.h"
#include "StatsView.h"
#include "Texts.h"
#include "Towers.h"
#include "TowerView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TowerWindow"


using BAppearanceKit::BAccentButton;
using BAppearanceKit::BOverlayScrollView;
using BAppearanceKit::BTextField;
using BAppearanceKit::BToolSeparator;


enum {
	kMsgSpeed = 'sped',
	kMsgPause = 'paus',
	kMsgMood = 'mood',
	kMsgRentView = 'rntv',
	kMsgWaitView = 'wtvw',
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
	kMsgCutOffAnyway = 'cuty',
	kMsgNew = 'newt',
	kMsgOpen = 'opnt',
	kMsgRenameTower = 'rnam',
	kMsgNewName = 'nnam',
	kMsgNameTyped = 'nmty',
	kMsgFolder = 'fold',
	kMsgSettings = 'sets',
	kMsgFullScreen = 'full',
	kMsgGoBack = 'goba',
	kMsgRemoveAnyway = 'rmyy',
	kMsgStart = 'strt',
	kMsgContinue = 'cont',
	kMsgTowers = 'twrs',
	kMsgHelp = 'help',
	kMsgRedo = 'redo',
	kMsgSells = 'sell',			// or lets
	kMsgCancelMove = 'mvno',
	kMsgPhoto = 'phto',
	kMsgDoneSeen = 'dnsn'
};

enum {
	kNoTask = 0,
	kFireTask,
	kCalledTask,
	kFightTask,
	kThreatTask,
	kLiftTask
};

// Beside the folder "towers"
static const char* const kSettings = "TowerUp/settings";
// Beside those of Preferences. "sound" and "music" are of before 1.5.
static const char* const kFields[] = { "window frame", "tower", "sound",
	"music", "map", "zoom", "left", "floor", "currency sign",
	"currency rate" };
static const bigtime_t kHoverTime = 4 * 1000000LL;
static const bigtime_t kNewsTime = 8 * 1000000LL;
static const bigtime_t kDoneTime = 15 * 1000000LL;
static const float kTip = 11;			// the point of the explanation
static const int32 kFirstDigitKey = 0x12;	// 1, in the upper row
static const int kSpeedSteps[SpeedControl::kSpeeds] = { 0, 1, 2, 3, 5,
	10 };
static const size_t kMostNews = 20;
static const float kFirstZoom = 22;		// at a scale of 1
// Round the panels, and between them, with a font of 12
static const float kEdge = 16;
static const float kBarRoom = 12;
static const float kNear = 10;
static const float kCardsEdge = 12;		// in the panel of the cards
static const float kMapWidth = 150;
static const float kNarrowMap = 110;
static const float kLeastMap = 72;
static const float kLeastFigure = 48;	// of a column
// From this width of the window the icons to build with are large, with their
// names. Small again takes a little less: nothing jumps at the edge.
static const float kWideBar = 1500;
static const float kWideSlack = 40;
static const float kLargeIcon = 40;
static const float kWideGap = 20;	// at both sides of a line, at most
static const float kMapHeight = 66;

// The name of a tower
class NameWindow : public BWindow {
public:
	// Over `game`, whose panels would go away under another kind of window
	NameWindow(BWindow* game, const BString& name)
		:
		BWindow(BRect(0, 0, 10, 10), B_TRANSLATE("Name of the tower"),
			B_TITLED_WINDOW_LOOK, B_FLOATING_SUBSET_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
				| B_CLOSE_ON_ESCAPE | B_AUTO_UPDATE_SIZE_LIMITS),
		fTarget(game),
		fBefore(name)
	{
		AddToSubset(game);
		fField = new BTextField("name");
		fField->SetText(name);
		fField->TextView()->SetMaxBytes(60);
		fField->TextView()->DisallowChar('/');
		fField->SetExplicitMinSize(BSize(be_plain_font->Size() * 22,
			B_SIZE_UNSET));
		fField->SetModificationMessage(new BMessage(kMsgNameTyped));
		fUse = new BAccentButton("use", B_TRANSLATE("OK"),
			new BMessage(kMsgNewName));
		BButton* const cancel = new BButton("cancel", B_TRANSLATE("Cancel"),
			new BMessage(B_QUIT_REQUESTED));
		BLayoutBuilder::Group<>(this, B_VERTICAL)
			.SetInsets(B_USE_WINDOW_INSETS)
			.Add(fField)
			.AddGroup(B_HORIZONTAL)
				.AddGlue()
				.Add(cancel)
				.Add(fUse)
				.End();
		SetDefaultButton(fUse);
		CenterIn(game->Frame());
		fField->MakeFocus();
		fField->TextView()->SelectAll();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == kMsgNewName) {
			BString name(fField->Text());
			name.Trim();
			if (name.IsEmpty())
				return;
			BMessage chosen(kMsgNewName);
			chosen.AddString("name", name);
			chosen.AddString("before", fBefore);
			fTarget.SendMessage(&chosen);
			Quit();
		} else if (message->what == kMsgNameTyped)
			fUse->SetEnabled(!BString(fField->Text()).Trim().IsEmpty());
		else
			BWindow::MessageReceived(message);
	}

private:
	BMessenger		fTarget;
	BButton*		fUse;
	BString			fBefore;	// the tower that it is about
	BTextField*		fField;
};


// "News (N)"
static BString
with_key(const char* text, const char* key)
{
	return BString(text) << " (" << key << ")";
}


static bool
is_choice(int task)
{
	return task == kFireTask || task == kThreatTask || task == kLiftTask;
}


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
		{ ',', 0, kMsgSettings },
		{ '+', 0, kMsgZoomIn },
		{ '=', 0, kMsgZoomIn },
		{ '-', 0, kMsgZoomOut },
		{ 'P', 0, kMsgPause },
		{ 'M', 0, kMsgMap },
		{ 'F', 0, kMsgPeoplePage },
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
	fMoving(-1),
	fDoneUntil(0),
	fFeastWaits(false),
	fByKeys(false),
	fGuideStep(0),
	fSavePanel(NULL),
	fShowsMap(true),
	fBarRoom(0),
	fGroup(-1),
	fTaskKind(kNoTask),
	fLeftLift(-1),
	fAtStart(true),
	fFront(-1),
	fFrontSpeed(1),
	fLastView(),
	fAway(false),
	fAwaySpeed(0),
	fTaskSpeed(0),
	fHeardTick(0),
	fHoverUntil(0),
	fNewsUntil(0),
	fUnread(0),
	fClosing(false),
	fStarted(false),
	fSpeedBefore(1),
	fTurn(0),
	fSaveRunner(NULL)
{
	_MakeLayout();
	_MakePanels();
	_SetSizes();

	add_shortcuts(this);
	AddShortcut('Z', B_COMMAND_KEY, new BMessage(kMsgUndo));
	AddShortcut('Z', B_COMMAND_KEY | B_SHIFT_KEY, new BMessage(kMsgRedo));
	{
		// While someone writes a name there
		BAutolock lock(fPanels[kInfoPanel]);
		add_shortcuts(fPanels[kInfoPanel]);
		// It may be about the name.
		fPanels[kInfoPanel]->AddShortcut('Z', B_COMMAND_KEY,
			new BMessage(kMsgUndo), fInfo);
		fPanels[kInfoPanel]->AddShortcut('Z', B_COMMAND_KEY | B_SHIFT_KEY,
			new BMessage(kMsgRedo));
	}
	for (const int which : { kStatsPanel, kNewPanel, kSettingsPanel }) {
		BAutolock lock(fPanels[which]);
		add_shortcuts(fPanels[which]);
	}
	_LoadSettings();
	fTower->SetTitle(true);
	_UpdateStart();
}


TowerWindow::~TowerWindow()
{
	delete fSaveRunner;
	delete fSavePanel;
}


void
TowerWindow::_MakeLayout()
{
	fTower = new TowerView();
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fTower);
}


BView*
TowerWindow::_MakeFigure(int which)
{
	static const IconName kIcons[kFigures] = { kIconTime, kIconMoney,
		kIconPeople, kIconClear };
	BGroupView* const row = new BGroupView(B_HORIZONTAL, 7);
	fFigureIcons[which] = new IconView(kIcons[which], 24);
	fFigureIcons[which]->SetCentered();
	row->GroupLayout()->AddView(fFigureIcons[which], 0);
	BGroupView* const lines = new BGroupView(B_VERTICAL, 0);
	GlassLabel* const value = new GlassLabel("");
	if (which == kStarsFigure)
		value->SetInk(kStarInk);
	fValues[which] = value;
	fValues[which]->SetFont(be_bold_font);
	fNotes[which] = new GlassLabel("", true);
	for (BStringView* const line : { fValues[which], fNotes[which] }) {
		line->SetTruncation(B_TRUNCATE_END);
		lines->GroupLayout()->AddView(line);
	}
	row->GroupLayout()->AddView(lines, 1);
	fFigureRows.push_back(row);
	return row;
}


bool
TowerWindow::_WidenFigure(int which)
{
	// With the same room for each digit it does not grow all the time. Which
	// one is the widest depends on the font: in Manrope it is the 0.
	float width = 0;
	for (BStringView* const view : { fValues[which], fNotes[which] }) {
		BString text(view->Text());
		char widest = '0';
		for (char digit = '1'; digit <= '9'; digit++) {
			if (view->StringWidth(&digit, 1) > view->StringWidth(&widest, 1))
				widest = digit;
		}
		for (int32 i = 0; i < text.Length(); i++) {
			if (text[i] >= '0' && text[i] <= '9')
				text.SetByteAt(i, widest);
		}
		// Each letter may be rounded by itself.
		width = std::max(width, ceilf(std::max(view->StringWidth(text),
			view->StringWidth(view->Text()))) + 4);
	}
	if (width <= fFigureWidths[which])
		return false;
	// _FitFigures() gives it to the column.
	fFigureWidths[which] = width;
	return true;
}


// Everything that follows the font and the screen: at the start, and again
// when one of them is another
void
TowerWindow::_SetSizes()
{
	const float unit = be_plain_font->Size() / 12;
	_SetLeastSize();
	const struct {
		float	spacing;
		float	x;
		float	y;
	} kSizes[kPanels] = {
		{ 0, 0, 0 },		// the speed
		{ 8, 12, 10 },		// info
		{ 10, kCardsEdge, kCardsEdge },
		{ 4, 12, 8 },		// the bar
		{ 7, 13, 6 },		// news
		{ 0, 0, 0 },		// the name
		{ 10, 14, 10 },		// task
		{ 0, 16, 16 },		// start
		{ 14, 14, 10 },		// move
		{ 0, 16, 14 },		// photo
		{ 0, 18, 12 },		// statistics
		{ 0, 18, 16 },		// new tower
		{ 0, 20, 14 },		// the settings
		{ 12, 14, 10 },		// an assignment is done
		{ 0, 18, 18 },		// the celebration
		{ 0, 14, 10 },		// keys
		{ 2, 14, 10 },		// what they build
		{ 0, 14, 12 }		// the explanation
	};
	for (int i = 0; i < kPanels; i++) {
		BAutolock lock(fPanels[i]);
		fPanels[i]->SetSizes(kSizes[i].spacing, kSizes[i].x, kSizes[i].y);
	}

	{
		BAutolock lock(fPanels[kDockPanel]);
		for (BGroupView* const row : fRows)
			row->GroupLayout()->SetSpacing(roundf(2 * unit));
		for (BGroupView* const row : fFigureRows)
			row->GroupLayout()->SetSpacing(roundf(7 * unit));
		for (BGroupView* const column : fColumns)
			column->GroupLayout()->SetSpacing(roundf(2 * unit));
		BFont small(be_plain_font);
		small.SetSize(roundf(small.Size() * 0.92f));
		for (BStringView* const note : fNotes)
			note->SetFont(&small);
		for (int i = 0; i < kFigures; i++) {
			fFigureWidths[i] = 0;
			_WidenFigure(i);
		}
	}

	fFigureRoom = -1;
	fLargeNeeds = 0;
	{
		// As wide as the button above it, so that their middles agree
		BAutolock lock(fPanels[kDockPanel]);
		fMore->SetExplicitMinSize(BSize(IconButton::WidthFor(24) - 1,
			B_SIZE_UNSET));
	}

	{
		BAutolock lock(fPanels[kTaskPanel]);
		BFont small(be_plain_font);
		small.SetSize(roundf(small.Size() * 0.92f));
		fTaskNote->SetFont(&small);
	}

	{
		BAutolock lock(fPanels[kCardsPanel]);
		fHomesHead->GroupLayout()->SetSpacing(roundf(12 * unit));
		fCardsHead->GroupLayout()->SetSpacing(roundf(28 * unit));
		fSells->SetLeast(roundf(200 * unit));
	}

	{
		BAutolock lock(fPanels[kPhotoPanel]);
		fPhoto->SetSizes();
	}

	{
		BAutolock lock(fPanels[kNewPanel]);
		fNew->SetSizes();
	}

	{
		BAutolock lock(fPanels[kSettingsPanel]);
		fSettings->SetSizes();
	}

	{
		BAutolock lock(fPanels[kFeastPanel]);
		fFeast->SetSizes();
	}

	{
		BAutolock lock(fPanels[kGuidePanel]);
		fGuide->SetSizes();
	}

	BAutolock lock(fPanels[kStartPanel]);
	fStartGroup->GroupLayout()->SetSpacing(roundf(8 * unit));
	const float wide = roundf(300 * unit);
	fNewTower->SetExplicitSize(BSize(B_SIZE_UNSET, B_SIZE_UNSET));
	const float high = fNewTower->PreferredSize().height;
	for (BButton* const button : { (BButton*)fContinue, fNewTower,
			fOpenTower, fSettingsButton, fQuitButton }) {
		button->SetExplicitSize(BSize(wide, high));
	}
}


// As small as the panels allow, and never more than there is room for
bool
TowerWindow::_SetLeastSize()
{
	const float unit = be_plain_font->Size() / 12;
	BSize room;
	game_window_room(this, room);
	const BSize least(std::min(floorf(980 * unit), floorf(room.width)),
		std::min(floorf(600 * unit), floorf(room.height)));
	fTower->SetExplicitMinSize(least);
	UpdateSizeLimits();
	// It may still have the size from a smaller screen.
	const BRect frame = Frame();
	if (frame.Width() >= least.width && frame.Height() >= least.height)
		return false;
	ResizeTo(std::max(frame.Width(), least.width),
		std::max(frame.Height(), least.height));
	return true;
}


void
TowerWindow::_MakePanels()
{
	// How fast it goes, by itself
	Panel* panel = fPanels[kTopPanel] = new Panel(this, "speed",
		B_HORIZONTAL, 0, true);
	fSpeeds = new SpeedControl(new BMessage(kMsgSpeed));
	fSpeeds->SetValue(1);
	fSpeeds->SetTarget(this);
	panel->Content()->AddView(fSpeeds);

	fMood = new IconButton(kIconMood, 24, "", new BMessage(kMsgMood));
	fMood->SetToggle(true);
	fMood->SetToolTip(with_key(B_TRANSLATE("Show satisfaction"), "S"));
	fRent = new IconButton(kIconRent, 24, "",
		new BMessage(kMsgRentView));
	fRent->SetToggle(true);
	fRent->SetToolTip(with_key(B_TRANSLATE("Show rents"), "R"));
	fWait = new IconButton(kIconWait, 24, "", new BMessage(kMsgWaitView));
	fWait->SetToggle(true);
	fWait->SetToolTip(with_key(B_TRANSLATE("Show where people wait"), "W"));
	fNewsButton = new IconButton(kIconNews, 24, "",
		new BMessage(kMsgNewsList));
	fNewsButton->SetToolTip(with_key(B_TRANSLATE("News"), "N"));
	fMore = new PanelToolButton("more", R5_GLYPH_MORE, new BMessage(kMsgMore));
	fMore->SetToolTip(with_key(B_TRANSLATE("More"), "F10"));

	// What was clicked
	panel = fPanels[kInfoPanel] = new Panel(this, "info", B_VERTICAL,
		0, false, true, kMsgCloseInfo);
	fInfo = new InfoPanel(fTower);
	fInfoScroll = new BOverlayScrollView("scroll", fInfo, 0, false, true,
		B_NO_BORDER);
	panel->Content()->AddView(fInfoScroll, 1);

	// What can be built
	panel = fPanels[kCardsPanel] = new Panel(this, "cards", B_VERTICAL, 10,
		false);
	fPalette = new BuildPalette();
	fHomesHead = new BGroupView(B_HORIZONTAL, 12);
	GlassLabel* const homes = new GlassLabel(B_TRANSLATE("Condos"));
	homes->SetFont(be_bold_font);
	fSells = new PanelChoice("sells", new BMessage(kMsgSells));
	fSells->AddSegment(B_TRANSLATE("Sell"));
	fSells->AddSegment(B_TRANSLATE_COMMENT("Rent out", "condos"));
	fSells->SetEqualWidths(true);
	fSells->SetAccentChosen(true);
	fSells->SetTarget(this);
	fHomesHead->GroupLayout()->AddView(homes);
	fHomesHead->GroupLayout()->AddView(fSells);
	fHomesNote = new GlassLabel(B_TRANSLATE("You get the money at once."),
		true);
	fHomesHead->GroupLayout()->AddView(fHomesNote);
	fHomesHead->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	fHomesHead->Hide();
	BGroupView* const cards = new BGroupView(B_HORIZONTAL, 0);
	fGroupName = new GlassLabel("");
	fGroupName->SetFont(be_bold_font);
	fCardsHead = new BGroupView(B_HORIZONTAL, 28);
	fCardsHead->GroupLayout()->AddView(fGroupName);
	fCardsHead->GroupLayout()->AddView(fHomesHead);
	fCardsHead->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	panel->Content()->AddView(fCardsHead);
	panel->Content()->AddView(cards);
	fCardsScroll = new BOverlayScrollView("cards", fPalette, 0, true, false,
		B_NO_BORDER);
	// At the ends when there are more than fit, as BCardStrip has
	fCardsBack = new PanelToolButton("back", R5_GLYPH_BACK,
		new BMessage(kMsgCardsBack));
	fCardsForward = new PanelToolButton("forward", R5_GLYPH_FORWARD,
		new BMessage(kMsgCardsForward));
	fPalette->SetArrows(fCardsBack, fCardsForward);
	cards->GroupLayout()->AddView(fCardsBack);
	cards->GroupLayout()->AddView(fCardsScroll);
	cards->GroupLayout()->AddView(fCardsForward);
	for (PanelToolButton* const button : { fCardsBack, fCardsForward }) {
		button->SetToolTip(B_TRANSLATE("More"));
		button->SetTarget(fPalette);
		button->Hide();
	}

	// One bar below, as wide as the window
	panel = fPanels[kDockPanel] = new Panel(this, "bar", B_HORIZONTAL, 0,
		false);
	panel->SetFlat();
	// Its shadow must not fall on the tab, which is shown after it.
	panel->SetStaysBehind();
	const auto add_rows = [this](std::vector<BView*> upper,
			std::vector<BView*> lower) {
		BGroupView* const column = new BGroupView(B_VERTICAL, 2);
		for (const auto& views : { upper, lower }) {
			BGroupView* const row = new BGroupView(B_HORIZONTAL, 2);
			for (BView* const view : views)
				row->GroupLayout()->AddView(view);
			column->GroupLayout()->AddView(row);
			fRows.push_back(row);
		}
		fColumns.push_back(column);
		return column;
	};
	const auto add_part = [panel](BView* view) {
		// The room that is left goes to both sides of the lines.
		BGroupLayout* const all = panel->Content();
		BToolSeparator* const line = new BToolSeparator();
		all->AddItem(BSpaceLayoutItem::CreateGlue());
		all->AddView(line);
		all->AddItem(BSpaceLayoutItem::CreateGlue());
		all->AddView(view);
		return line;
	};

	fFigureGroup = new BGroupView(B_HORIZONTAL, 16);
	for (const auto& column : kFigureColumns) {
		BGroupView* const both = new BGroupView(B_VERTICAL, 2);
		for (const int which : column)
			both->GroupLayout()->AddView(_MakeFigure(which));
		fFigureGroup->GroupLayout()->AddView(both);
		fColumns.push_back(both);
	}
	panel->Content()->AddView(fFigureGroup);
	panel->SetPressMessage(kMsgTowerPage, fFigureGroup);

	// The names of the groups are with their cards.
	for (int i = 0; i < BuildPalette::CountGroups(); i++) {
		BMessage* const message = new BMessage(kMsgGroup);
		message->AddInt32("group", i);
		IconButton* const button = new IconButton(BuildPalette::GroupIcon(i), 24,
			"", message);
		button->SetTarget(this);
		BString number;
		number << i + 1;
		button->SetToolTip(with_key(BuildPalette::GroupName(i), number));
		fGroups.push_back(button);
	}
	fRemove = new IconButton(kIconDemolish, 24, "",
		new BMessage(kMsgRemoveTool));
	fRemove->SetToggle(true);
	fRemove->SetToolTip(with_key(B_TRANSLATE("Demolish"),
		B_TRANSLATE("Delete")));
	fRemove->SetTarget(this);
	fUndo = new PanelToolButton("undo", R5_GLYPH_UNDO, new BMessage(kMsgUndo));
	fUndo->SetToolTip(B_TRANSLATE("Undo"));
	fRedo = new PanelToolButton("redo", R5_GLYPH_REDO, new BMessage(kMsgRedo));
	fRedo->SetToolTip(B_TRANSLATE("Redo"));
	for (PanelToolButton* const button : { fUndo, fRedo }) {
		button->SetEnabled(false);
		button->SetTarget(this);
	}
	fBuild = add_rows({}, {});
	fBuildRows[0] = fRows[0];
	fBuildRows[1] = fRows[1];
	fUndoBox = new BGroupView(B_VERTICAL, 2);
	fColumns.push_back(fUndoBox);
	fBuildRows[0]->GroupLayout()->AddView(fUndoBox);
	_ArrangeBuild(false);
	add_part(fBuild);

	for (BControl* const button : { (BControl*)fMood, (BControl*)fRent,
			(BControl*)fWait, (BControl*)fNewsButton, (BControl*)fMore }) {
		button->SetTarget(this);
	}
	add_part(add_rows({ fMood, fRent, fWait }, { fNewsButton, fMore }));
	fRows.back()->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	fMap = new MapView(fTower);
	fMapLine = add_part(fMap);

	panel = fPanels[kNamePanel] = new Panel(this, "name", B_HORIZONTAL, 0,
		false);
	panel->SetFlat();
	panel->SetNoShadow();
	const char* const tower = B_TRANSLATE_COMMENT("Tower", "on the tab of the "
		"bar at the bottom; a click opens the page about the player's tower");
	if (!panel->BecomeTab(tower, kMsgTowerPage)) {
		panel->SetPressMessage(kMsgTowerPage);
		panel->Content()->AddView(new NameTab(tower));
	}

	// The last message, for a while, or what something costs
	panel = fPanels[kNewsPanel] = new Panel(this, "news", B_HORIZONTAL,
		0, true);
	fLine = new GlassLabel("");
	fLine->SetTruncation(B_TRUNCATE_END);
	panel->Content()->AddView(new IconView(kIconNews, 20));
	panel->Content()->AddView(fLine);

	// A fire or a threat asks for a choice.
	panel = fPanels[kTaskPanel] = new Panel(this, "task", B_HORIZONTAL,
		0, false);
	fTaskIcon = new IconView(kIconFire, 28);
	fTaskText = new GlassLabel("");
	fTaskText->SetFont(be_bold_font);
	fTaskNote = new GlassLabel("", true);
	BGroupView* const taskTexts = new BGroupView(B_VERTICAL, 0);
	taskTexts->GroupLayout()->AddView(fTaskText);
	taskTexts->GroupLayout()->AddView(fTaskNote);
	fTaskNote->Hide();
	fTaskMain = new BAccentButton("main", "", new BMessage(kMsgTaskMain));
	fTaskOther = new BButton("other", "", new BMessage(kMsgTaskOther));
	fTaskMain->SetToolTip("Enter");
	fTaskOther->SetToolTip(B_TRANSLATE("Shift Enter"));
	fTaskMain->SetTarget(this);
	fTaskOther->SetTarget(this);
	panel->Content()->AddView(fTaskIcon);
	panel->Content()->AddView(taskTexts);
	panel->Content()->AddView(fTaskOther);
	panel->Content()->AddView(fTaskMain);

	// The start screen: under the name of the game
	panel = fPanels[kStartPanel] = new Panel(this, "start", B_VERTICAL,
		0, false);
	fContinue = new BAccentButton("continue", "",
		new BMessage(kMsgContinue));
	fStartNote = new GlassLabel("", true);
	fStartNote->SetAlignment(B_ALIGN_CENTER);
	fNewTower = new BButton("new", B_TRANSLATE("New tower" B_UTF8_ELLIPSIS),
		new BMessage(kMsgNew));
	fOpenTower = new BButton("open",
		B_TRANSLATE("Open tower" B_UTF8_ELLIPSIS), new BMessage(kMsgTowers));
	fSettingsButton = new BButton("settings",
		B_TRANSLATE("Settings" B_UTF8_ELLIPSIS), new BMessage(kMsgSettings));
	fQuitButton = new BButton("quit", B_TRANSLATE("Quit"),
		new BMessage(B_QUIT_REQUESTED));
	fStartGroup = new MarkGroup(B_VERTICAL, 8);
	panel->Content()->AddView(fStartGroup);
	fStartGroup->GroupLayout()->AddView(fContinue);
	fStartGroup->GroupLayout()->AddView(fStartNote);
	for (BButton* const button : { (BButton*)fContinue, fNewTower,
			fOpenTower, fSettingsButton, fQuitButton }) {
		button->SetTarget(this);
		if (button != fContinue)
			fStartGroup->GroupLayout()->AddView(button);
	}

	// While something goes to another place
	panel = fPanels[kMovePanel] = new Panel(this, "move", B_HORIZONTAL, 0,
		false);
	fMoveText = new GlassLabel("");
	fMoveText->SetFont(be_bold_font);
	BGroupView* const moveTexts = new BGroupView(B_VERTICAL, 0);
	moveTexts->GroupLayout()->AddView(fMoveText);
	moveTexts->GroupLayout()->AddView(new GlassLabel(
		B_TRANSLATE("Click a free spot."), true));
	BButton* const stay = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(kMsgCancelMove));
	stay->SetTarget(this);
	panel->Content()->AddView(moveTexts);
	panel->Content()->AddView(stay);

	panel = fPanels[kPhotoPanel] = new Panel(this, "photo", B_VERTICAL, 0,
		false);
	fPhoto = new PhotoView(fTower);
	panel->Content()->AddView(fPhoto);

	// Large, and there alone
	panel = fPanels[kStatsPanel] = new Panel(this, "statistics", B_VERTICAL,
		0, false, true, kMsgStatsClose);
	fStats = new StatsView(fTower);
	panel->Content()->AddView(fStats);

	panel = fPanels[kNewPanel] = new Panel(this, "new tower", B_VERTICAL, 0,
		false, true, kMsgNewTowerClose);
	panel->SetTitle(B_TRANSLATE("New tower"));
	fNew = new NewTowerView();
	panel->Content()->AddView(fNew);
	panel->SetEnterGoesOn();

	panel = fPanels[kSettingsPanel] = new Panel(this, "settings", B_VERTICAL,
		0, false, true, kMsgSettingsClose);
	panel->SetTitle(B_TRANSLATE("Settings"));
	fSettings = new SettingsView();
	panel->Content()->AddView(fSettings);

	panel = fPanels[kDonePanel] = new Panel(this, "done", B_HORIZONTAL, 0,
		false);
	fDoneText = new GlassLabel("");
	fDoneText->SetFont(be_bold_font);
	fDoneNote = new GlassLabel("", true);
	BGroupView* const doneTexts = new BGroupView(B_VERTICAL, 0);
	doneTexts->GroupLayout()->AddView(fDoneText);
	doneTexts->GroupLayout()->AddView(fDoneNote);
	fDoneButton = new BAccentButton("nice",
		B_TRANSLATE_COMMENT("Nice", "an assignment is done"),
		new BMessage(kMsgDoneSeen));
	fDoneButton->SetTarget(this);
	panel->Content()->AddView(new IconView(kIconMoney, 28));
	panel->Content()->AddView(doneTexts);
	panel->Content()->AddView(fDoneButton);

	panel = fPanels[kFeastPanel] = new Panel(this, "celebration", B_VERTICAL,
		0, false);
	fFeast = new FeastView();
	panel->Content()->AddView(fFeast);

	// Building with the keys: which ones, and what would come
	panel = fPanels[kKeysPanel] = new Panel(this, "keys", B_HORIZONTAL, 0,
		false);
	fKeyBar = new KeyBar();
	panel->Content()->AddView(fKeyBar);
	panel = fPanels[kHintPanel] = new Panel(this, "hint", B_VERTICAL, 0,
		false);
	fHintName = new GlassLabel("");
	fHintName->SetFont(be_bold_font);
	fHintLine = new GlassLabel("");
	panel->Content()->AddView(fHintName);
	panel->Content()->AddView(fHintLine);

	panel = fPanels[kGuidePanel] = new Panel(this, "explanation", B_VERTICAL,
		0, false);
	fGuide = new GuideView();
	panel->Content()->AddView(fGuide);

	for (int i = 0; i < kPanels; i++) {
		fShows[i] = i != kInfoPanel && i != kCardsPanel && i != kTaskPanel
			&& i != kMovePanel && i != kPhotoPanel && i != kStatsPanel
			&& i != kNewsPanel && i < kNewPanel;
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
	const BRect all = ConvertToScreen(Bounds());
	const BSize& bar = sizes[kDockPanel];
	const BSize& name = sizes[kNamePanel];
	const BSize& cards = sizes[kCardsPanel];
	const float top = all.bottom - bar.height;
	places[kDockPanel] = BPoint(all.left, top);
	places[kNamePanel] = BPoint(all.left, top - name.height);
	float high = name.height;
	fTabAbove = 0;
	{
		Panel* const tab = fPanels[kNamePanel];
		BAutolock lock(tab);
		if (tab->IsTab()) {
			// Its tab ends where the bar begins.
			const float border = tab->Border();
			places[kNamePanel] = BPoint(all.left + border, top + border);
			fTabAbove = tab->TabHeight();
			high = fTabAbove - border;
		}
	}
	// Above their buttons; the bar is in its place already.
	BRect button;
	{
		BAutolock lock(fPanels[kDockPanel]);
		button = fGroups[0]->ConvertToScreen(fGroups[0]->Bounds());
	}
	places[kCardsPanel] = BPoint(std::max(area.left, std::min(button.left,
		area.right - cards.width)), top - near - cards.height);
	// Not over the tab
	if (places[kCardsPanel].x < all.left + name.width + near)
		places[kCardsPanel].y -= high;
}


void
TowerWindow::_FitCards(BSize most)
{
	const float unit = be_plain_font->Size() / 12;
	const float wide = most.width - 2 * roundf(kCardsEdge * unit);
	const BSize cards = fPalette->PreferredSize();
	const bool more = cards.width > wide;
	float arrows = 0;
	for (BView* const button : { (BView*)fCardsBack, (BView*)fCardsForward }) {
		if (more != !button->IsHidden(button)) {
			if (more)
				button->Show();
			else
				button->Hide();
		}
		arrows += button->PreferredSize().width + 1;
	}
	// Its text begins above the first card.
	fCardsHead->GroupLayout()->SetInsets(more ? roundf(arrows / 2) : 0, 0, 0,
		0);
	const BSize size(more ? wide - arrows : cards.width, cards.height);
	if (fCardsScroll->ExplicitMinSize() != size)
		fCardsScroll->SetExplicitSize(size);
	fPanels[kCardsPanel]->Renew();
}


// With less room the parts are closer together and the map is narrower, and
// then the icons beside the figures go.
void
TowerWindow::_SetFigures(int fit)
{
	const float unit = be_plain_font->Size() / 12;
	fPanels[kDockPanel]->SetSizes(fit > 0 ? 1 : 4, fit > 0 ? 8 : 12, 8);
	fFigureGroup->GroupLayout()->SetSpacing(roundf((fit > 0 ? 8 : 16)
		* unit));
	fMap->SetSize(BSize(roundf((fit > 0 ? kNarrowMap : kMapWidth) * unit) - 1,
		roundf(kMapHeight * unit) - 1));
	for (IconView* const icon : fFigureIcons) {
		const bool hidden = icon->IsHidden(icon);
		if (fit == 2 && !hidden)
			icon->Hide();
		else if (fit != 2 && hidden)
			icon->Show();
	}
}


void
TowerWindow::_PutMap(bool there)
{
	for (BView* const view : { (BView*)fMap, fMapLine }) {
		if (view->IsHidden(view) != there)
			continue;
		if (there)
			view->Show();
		else
			view->Hide();
	}
}


// In two rows, or large in one row with their names
void
TowerWindow::_ArrangeBuild(bool large)
{
	std::vector<IconButton*> buttons(fGroups);
	buttons.push_back(fRemove);
	std::vector<BString> names;
	float width = 0;
	for (size_t i = 0; i < buttons.size(); i++) {
		names.push_back(i < fGroups.size() ? BuildPalette::GroupShortName(i)
			: B_TRANSLATE("Demolish"));
		width = std::max(width, IconButton::WidthForName(names[i]));
	}
	for (size_t i = 0; i < buttons.size(); i++) {
		buttons[i]->SetSize(large ? kLargeIcon : 24, large ? names[i] : "",
			width);
	}
	if (fUndo->Parent() != NULL && large == fLarge)
		return;
	fLarge = large;
	for (IconButton* const button : buttons)
		button->RemoveSelf();
	fUndo->RemoveSelf();
	fRedo->RemoveSelf();
	const int half = buttons.size() / 2;
	for (int i = 0; i < (int)buttons.size(); i++) {
		// Before the box of Undo and Redo
		if (large || i < half)
			fBuildRows[0]->GroupLayout()->AddView(i, buttons[i]);
		else
			fBuildRows[1]->GroupLayout()->AddView(buttons[i]);
	}
	(large ? fUndoBox : fBuildRows[0])->GroupLayout()->AddView(fUndo);
	(large ? fUndoBox : fBuildRows[1])->GroupLayout()->AddView(fRedo);
	// Hide() and Show() count, so a second Hide() would need two of Show().
	for (BView* const view : { fUndoBox, fBuildRows[1] }) {
		const bool shows = (view == fUndoBox) == large;
		if (shows && view->IsHidden(view))
			view->Show();
		else if (!shows && !view->IsHidden(view))
			view->Hide();
	}
	// A view that is attached again has a solid ground, not glass.
	if (fBuild->Window() != NULL)
		dress_views(fBuild);
}


// The buttons to build with are in the middle of the bar, the figures and the
// map close to them. The bar has the room that is left at its ends.
void
TowerWindow::_StartFromMiddle(float room)
{
	Panel* const bar = fPanels[kDockPanel];
	const float unit = be_plain_font->Size() / 12;
	const float left = roundf(12 * unit);
	const float gap = roundf(kWideGap * unit);
	const float all = room + 1;
	const float wanted = bar->WantedSize(BSize(1e6f, 1e6f)).width + 1;
	// Two of the gaps are at each of the three lines.
	const float ends = floorf(all - wanted - 6 * gap);
	if (ends <= 0)
		return;
	const float spacing = bar->Content()->Spacing();
	const float before = left + wanted_size(fFigureGroup).width + 1
		+ wanted_size(fMapLine).width + 1 + 4 * spacing + 2 * gap;
	const float build = wanted_size(fBuild).width + 1;
	const float extra = std::max(0.0f, std::min(ends,
		roundf((all - build) / 2 - before)));
	const float high = roundf(8 * unit);
	bar->Content()->SetInsets(left + extra, high, left + ends - extra, high);
	bar->Renew();
}


// False if the bar is too wide with the map. Without it the last step fits, as
// long as the window has room for the buttons themselves. With `whole` false if
// anything has to be smaller.
bool
TowerWindow::_FitBar(float room, bool map, bool whole)
{
	Panel* const bar = fPanels[kDockPanel];
	const float unit = be_plain_font->Size() / 12;
	float widths[2];
	const auto too_wide = [&]() {
		// Both of a column are as wide as the widest: a layout puts a
		// narrower one in the middle, and its icon and texts would not be
		// under those of the other.
		for (int i = 0; i < 2; i++) {
			for (const int which : kFigureColumns[i]) {
				for (BStringView* const view : { fValues[which],
						fNotes[which] }) {
					view->SetExplicitSize(BSize(widths[i], B_SIZE_UNSET));
				}
			}
		}
		bar->Renew();
		return bar->WantedSize(BSize(1e6f, 1e6f)).width - room;
	};
	_PutMap(map);
	float excess = 0;
	// Only what does not fit may be narrower: a layout shares the room
	// between all that can grow, also while there is enough.
	for (const bool full : { true, false }) {
		const auto least = [this, full](int which) {
			return full || which == kMoneyFigure ? fFigureWidths[which]
				: roundf(fFigureWidths[which] * 0.6f);
		};
		for (int i = 0; i < 2; i++) {
			widths[i] = std::max(least(kFigureColumns[i][0]),
				least(kFigureColumns[i][1]));
		}
		for (int fit = full ? 0 : 2; fit <= 2; fit++) {
			_SetFigures(fit);
			excess = too_wide();
			if (excess <= 0)
				return true;
			if (whole) {
				fLargeNeeds = room + excess;
				return false;
			}
		}
		// A narrower map comes before shorter texts.
		const float narrow = floorf(roundf(kNarrowMap * unit) - excess);
		if (map && narrow >= roundf(kLeastMap * unit)) {
			fMap->SetSize(BSize(narrow - 1, roundf(kMapHeight * unit) - 1));
			bar->Renew();
			return true;
		}
	}
	if (map)
		return false;
	// An amount of money is the last to be cut off.
	for (const int i : { 1, 0 }) {
		const float less = std::max(0.0f, std::min(excess,
			widths[i] - roundf(kLeastFigure * unit)));
		widths[i] -= less;
		excess -= less;
	}
	too_wide();
	return true;
}


// As much as fits in the width of the window. The map goes when there is no
// room for it, and comes back.
void
TowerWindow::_FitFigures(float room)
{
	if (room == fFigureRoom)
		return;
	fFigureRoom = room;
	const float unit = be_plain_font->Size() / 12;
	const float slack = roundf(kWideSlack * unit);
	const float wide = roundf(kWideBar * unit);
	const float from = std::max(wide,
		fLargeNeeds > 0 ? fLargeNeeds + slack : 0);
	if (room + 1 >= (fLarge ? wide - slack : from)) {
		_ArrangeBuild(true);
		if (_FitBar(room, fShowsMap, true)) {
			fMapFits = true;
			_StartFromMiddle(room);
			return;
		}
	}
	_ArrangeBuild(false);
	fMapFits = !fShowsMap || _FitBar(room, true);
	if (!fShowsMap || !fMapFits)
		_FitBar(room, false);
}


// Which button of the bar a step of the explanation is about, or -1
static int
guide_group(int step)
{
	return step == 1 || step == 3 ? 0 : step == 2 || step == 4 ? 1
		: step == 5 ? 3 : -1;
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
	float tabs[kPanels];
	for (int i = 0; i < kPanels; i++) {
		BAutolock lock(fPanels[i]);
		tabs[i] = fPanels[i]->TabHeight();
		BSize most = area.Size();
		if (i == kInfoPanel) {
			fInfoScroll->SetExplicitMinSize(BSize(B_SIZE_UNSET, 60));
			fInfoScroll->SetExplicitPreferredSize(wanted_size(fInfo));
		} else if (i == kCardsPanel)
			_FitCards(most);
		else if (i == kNewPanel) {
			fNew->SetRoom(BSize(area.Width() - 2 * roundf(18 * unit),
				area.Height() - tabs[i] - 2 * roundf(16 * unit)));
			fPanels[i]->Renew();
		} else if (i == kStatsPanel) {
			fStats->SetRoom(BSize(std::min(area.Width(),
					roundf(1240 * unit)) - 2 * roundf(18 * unit),
				std::min(area.Height() - tabs[i], roundf(745 * unit))
					- 2 * roundf(12 * unit)));
		}
		sizes[i] = fPanels[i]->WantedSize(most);
	}
	if (!fKnowsCorners) {
		ask_lower_corners(this, fLeftCorner, fRightCorner);
		fKnowsCorners = true;
	}
	{
		const BRect all = ConvertToScreen(Bounds());
		BAutolock lock(fPanels[kDockPanel]);
		fPanels[kDockPanel]->SetLowerCorners(fLeftCorner, fRightCorner);
		_FitFigures(all.Width());
		BSize& bar = sizes[kDockPanel];
		bar = BSize(all.Width(), fPanels[kDockPanel]->WantedSize(
			all.Size()).height);
		// First: the cards and the explanation look where its buttons are.
		fPanels[kDockPanel]->Place(BPoint(all.left, all.bottom - bar.height),
			bar);
		fPanels[kDockPanel]->Layout(false);
	}
	_PlaceLower(sizes, places);
	const auto middle = [&area](const BSize& size) {
		return roundf((area.left + area.right - size.width) / 2);
	};

	places[kTopPanel] = area.LeftTop();
	const float under = places[kTopPanel].y + sizes[kTopPanel].height + near;
	places[kKeysPanel] = BPoint(area.left, under);
	places[kHintPanel] = BPoint(area.left, under + sizes[kKeysPanel].height
		+ roundf(8 * unit));
	// One below the other in the middle, and below the keys
	float below = fShows[kKeysPanel] ? under + sizes[kKeysPanel].height + near
		: area.top;
	{
		// The last message first, beside the page and not under it
		const float right = fShows[kInfoPanel]
			? area.right - sizes[kInfoPanel].width - near : area.right;
		const float left = area.left + sizes[kTopPanel].width + near;
		BAutolock lock(fPanels[kNewsPanel]);
		const float around = 60 * unit;
		const float wanted = ceilf(fLine->StringWidth(fLine->Text())) + 4;
		fLine->SetExplicitSize(BSize(std::max(40 * unit,
			std::min(right - left - around, wanted)), B_SIZE_UNSET));
		const BSize size = fPanels[kNewsPanel]->WantedSize(area.Size());
		sizes[kNewsPanel] = size;
		places[kNewsPanel] = BPoint(std::max(left,
			std::min(middle(size), right - size.width)), below);
		if (fShows[kNewsPanel])
			below += size.height + near;
	}
	for (const int which : { kTaskPanel, kMovePanel, kDonePanel }) {
		places[which] = BPoint(middle(sizes[which]), below);
		if (fShows[which])
			below += sizes[which].height + near;
	}
	places[kFeastPanel] = BPoint(middle(sizes[kFeastPanel]), std::max(
		area.top, places[kDockPanel].y - near - sizes[kFeastPanel].height));
	places[kPhotoPanel] = BPoint(middle(sizes[kPhotoPanel]), std::max(
		area.top, std::min(under, area.bottom - sizes[kPhotoPanel].height)));

	const ::Frame title = Scene::TitlePlace(fTower->Bounds().IntegerWidth() + 1,
		fTower->Bounds().IntegerHeight() + 1);
	const BPoint start = fTower->ConvertToScreen(BPoint(title.left,
		title.bottom)) + BPoint(0, gap);
	places[kStartPanel] = BPoint(start.x, std::max(area.top,
		std::min(start.y, area.bottom - sizes[kStartPanel].height)));

	// Between what is above and what is below it, and wider with a scroll bar
	BSize& info = sizes[kInfoPanel];
	const float wanted = info.height;
	const float bar = roundf(kBarRoom * unit);
	info.width -= fBarRoom;
	fBarRoom = 0;
	for (;;) {
		const auto meets = [&](int which) {
			return fShows[which] && places[which].x + sizes[which].width
				+ near > area.right - info.width;
		};
		float high = area.top;
		for (const int which : { kTaskPanel, kMovePanel, kDonePanel }) {
			if (meets(which)) {
				high = std::max(high, places[which].y + sizes[which].height
					+ near);
			}
		}
		high += tabs[kInfoPanel];
		float low = area.bottom;
		for (const int which : { kCardsPanel, kDockPanel }) {
			if (meets(which))
				low = std::min(low, places[which].y - near);
		}
		info.height = std::min(wanted, std::max(120.0f, low - high));
		places[kInfoPanel] = BPoint(area.right - info.width, high);
		if (info.height >= wanted || fBarRoom > 0)
			break;
		fBarRoom = bar;
		info.width += bar;
	}

	// In the middle, with their tab
	for (const int which : { kStatsPanel, kNewPanel, kSettingsPanel }) {
		const float top = area.top + tabs[which];
		places[which] = BPoint(middle(sizes[which]), roundf(std::max(top,
			(top + area.bottom - sizes[which].height) / 2)));
	}

	_PlaceGuide(sizes, places, under);
	if (_IsShown(kGuidePanel)) {
		// A message goes below the explanation when that is in its place.
		const BRect guide(places[kGuidePanel], sizes[kGuidePanel]);
		float next = guide.bottom + near;
		for (const int which : { kNewsPanel, kTaskPanel, kMovePanel,
				kDonePanel }) {
			if (!fShows[which] || !BRect(places[which], sizes[which])
					.Intersects(guide)) {
				continue;
			}
			places[which].y = next;
			next += sizes[which].height + near;
		}
	}
	for (int i = 0; i < kPanels; i++) {
		BAutolock lock(fPanels[i]);
		fPanels[i]->Place(_MovedPlace(i, places[i], sizes[i]), sizes[i]);
		if (i == kNewPanel)
			fPanels[i]->Layout(false);
		BString more;
		if (i == kInfoPanel) {
			fInfo->SetBarRoom(fBarRoom);
			// The page may be another one in a panel of the same size.
			fPanels[i]->Layout(true);
			fInfo->ShowName();
			float first = 0;
			float last = 0;
			BScrollBar* const bar = fInfo->ScrollBar(B_VERTICAL);
			if (bar != NULL)
				bar->GetRange(&first, &last);
			more.SetToFormat(", page %g, scrolls to %g",
				wanted_size(fInfo).height, last);
		}
		fPanels[i]->Report(area.Size(), more);
	}
}


// Above the button that it is about, or below the figures, with a point
// towards it. The bar has its place already.
void
TowerWindow::_PlaceGuide(const BSize* sizes, BPoint* places, float under)
{
	if (!_IsShown(kGuidePanel)) {
		fTower->SetTip(BPoint(), 0, make_color(0, 0, 0));
		return;
	}
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kEdge * unit);
	const float near = roundf(kNear * unit);
	const float tip = roundf(kTip * unit);
	const BRect area = ConvertToScreen(Bounds()).InsetByCopy(gap, gap);
	const BSize& size = sizes[kGuidePanel];
	const int group = guide_group(fGuideStep);
	BPoint& place = places[kGuidePanel];
	// The last step is about the figures.
	BView* const about = group < 0 ? (BView*)fFigureGroup : fGroups[group];
	BRect button;
	{
		BAutolock lock(fPanels[kDockPanel]);
		button = about->ConvertToScreen(about->Bounds());
	}
	const float at = roundf((button.left + button.right) / 2);
	float top = places[kNamePanel].y - fTabAbove;
	if (fShows[kCardsPanel])
		top = std::min(top, places[kCardsPanel].y);
	place.y = std::max(area.top, top - near - tip - size.height - 1);
	place.x = std::max(area.left, std::min(area.right - size.width,
		at - roundf(103 * unit)));
	if (group >= 0 && fGuideSpot.cells > 0) {
		const BRect spot = _SpotOnScreen().InsetByCopy(-near, -near);
		const BRect free = _FreePlace(sizes, places, under);
		const BPoint corners[] = { place,
			BPoint(free.right - size.width, free.top), free.LeftTop(),
			BPoint(free.right - size.width, free.bottom - size.height),
			BPoint(free.left, free.bottom - size.height) };
		for (const BPoint& corner : corners) {
			if (BRect(corner, size).Intersects(spot))
				continue;
			if (corner != place) {
				// Away from its button there is nothing to point at.
				place = corner;
				fTower->SetTip(BPoint(), 0, make_color(0, 0, 0));
				return;
			}
			break;
		}
	}
	rgb_color color = has_high_contrast() ? make_color(255, 255, 255)
		: ui_color(B_PANEL_BACKGROUND_COLOR);
	const BPoint point(at, place.y + size.height + 1);
	fTower->SetTip(fTower->ConvertFromScreen(point), tip, color);
}


// Where the player moved it, as long as that is on the screen
BPoint
TowerWindow::_MovedPlace(int which, BPoint place, BSize size)
{
	BPoint offset;
	if (!fPanels[which]->IsMoved(offset))
		return place;
	const BRect screen = BScreen(this).Frame();
	const BPoint moved = Frame().LeftTop() + offset;
	return BPoint(std::max(screen.left, std::min(moved.x,
			screen.right - size.width)),
		std::max(screen.top + fPanels[which]->TabHeight(), std::min(moved.y,
			screen.bottom - 40)));
}


void
TowerWindow::_ShowPanel(int which, bool shows)
{
	if (fShows[which] == shows)
		return;
	bool before[kPanels];
	for (int i = 0; i < kPanels; i++)
		before[i] = _IsShown(i);
	fShows[which] = shows;
	if (!fStarted || fClosing || fAtStart || fFront >= 0)
		return;
	const bool active = _IsActive();
	_UpdatePanels(before);
	// Not while someone works in another program: this also happens by
	// itself, when a person whose page it is leaves the city.
	if (which == kInfoPanel && active)
		_TakeKeys();
}


bool
TowerWindow::_IsHere() const
{
	return !IsMinimized()
		&& (Workspaces() & (1 << current_workspace())) != 0;
}


// The game is in front: this window or one that belongs to it
bool
TowerWindow::_IsActive() const
{
	if (!_IsHere())
		return false;
	bool active = IsActive();
	for (int i = 0; i < kPanels; i++)
		active = active || fPanels[i]->IsActive();
	return active;
}


// The panel that is about something has the yellow tab, and passes on every
// key that nothing in it takes. Without one it is the game itself.
void
TowerWindow::_TakeKeys()
{
	// A question has them first, until it is answered.
	if (fRemoveAlert.LockTarget()) {
		BLooper* looper = NULL;
		fRemoveAlert.Target(&looper);
		BWindow* const alert = dynamic_cast<BWindow*>(looper);
		if (alert != NULL) {
			// First the server must know that it is there.
			alert->Sync();
			alert->Activate();
		}
		looper->Unlock();
		if (alert != NULL)
			return;
	}
	const int which = fFront == kStatsPanel || fFront == kNewPanel
			|| fFront == kSettingsPanel ? fFront
		: fFront < 0 && !fAtStart && fShows[kInfoPanel] ? kInfoPanel : -1;
	for (const int panel : { kInfoPanel, kStatsPanel, kNewPanel,
			kSettingsPanel }) {
		// First the server must know that it is there.
		BAutolock lock(fPanels[panel]);
		fPanels[panel]->Sync();
	}
	fTower->MakeFocus();
	if (which < 0) {
		Activate();
		return;
	}
	BAutolock lock(fPanels[which]);
	if (which == kNewPanel)
		fPanels[which]->TakeKeyboard();		// to type a name at once
	else
		fPanels[which]->Activate();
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


// Puts a panel in front of everything, or takes it away.
void
TowerWindow::_ShowSettings()
{
	if (fFront == kSettingsPanel) {
		_SetFront(-1);
		return;
	}
	if (!fAtStart)
		_PutToolAway();
	{
		BAutolock lock(fPanels[kSettingsPanel]);
		fSettings->Refresh();
	}
	_SetFront(kSettingsPanel);
}


void
TowerWindow::_SetFront(int which)
{
	if (which == fFront)
		return;
	const bool active = _IsActive();
	bool before[kPanels];
	for (int i = 0; i < kPanels; i++)
		before[i] = _IsShown(i);
	if (fFront >= 0) {
		BAutolock lock(fPanels[fFront]);
		fPanels[fFront]->ForgetPlace();
	}
	if (fFront == kNewPanel && !fAtStart)
		_SetSpeed(fFrontSpeed);
	fFront = which;
	if (which == kNewPanel && !fAtStart) {
		// The tower waits meanwhile.
		fFrontSpeed = fTower->Speed();
		_SetSpeed(0);
	}
	_UpdatePanels(before);
	if (active)
		_TakeKeys();
}


void
TowerWindow::_ShowStatistics()
{
	if (fAtStart || fFront == kNewPanel || fFront == kSettingsPanel)
		return;
	if (fFront == kStatsPanel) {
		_SetFront(-1);
		return;
	}
	_PutToolAway();
	_ShowGroup(-1);
	{
		BAutolock lock(fPanels[kStatsPanel]);
		fPanels[kStatsPanel]->SetTitle(fName);
		fStats->Refresh();
	}
	_SetFront(kStatsPanel);
}


void
TowerWindow::_ShowNewTower()
{
	if (fFront == kNewPanel)
		return;
	if (!fAtStart)
		_PutToolAway();
	{
		BAutolock lock(fPanels[kNewPanel]);
		fNew->Start(new_tower_name(), fPreferences.tasks != 0,
			fPreferences.guide != 0);
	}
	_SetFront(kNewPanel);
}


// What the arrows and Enter do now, or nothing without them
void
TowerWindow::_ShowKeys(const BMessage& about)
{
	const BString name(about.GetString("name", ""));
	const bool shows = !name.IsEmpty();
	if (shows) {
		{
			BAutolock lock(fPanels[kKeysPanel]);
			fKeyBar->Set(about.GetBool("sideways", true),
				about.GetBool("upward", true),
				about.GetString("enter", ""));
		}
		BAutolock lock(fPanels[kHintPanel]);
		fHintName->SetText(name);
		fHintLine->SetText(about.GetString("line", ""));
	}
	if (shows != fShows[kKeysPanel]) {
		_ShowPanel(kKeysPanel, shows);
		_ShowPanel(kHintPanel, shows);
	} else if (shows)
		_PlacePanels();
}


// An assignment is done.
void
TowerWindow::_ShowDone(const BString& text, int64_t money)
{
	{
		BAutolock lock(fPanels[kDonePanel]);
		fDoneText->SetText(text);
		BString note(money > 0 ? B_TRANSLATE("You get %money%.")
			: B_TRANSLATE("You get a free elevator car."));
		note.ReplaceFirst("%money%", money_text(money));
		fDoneNote->SetText(note);
	}
	fDoneUntil = system_time() + kDoneTime;
	_ShowPanel(kDonePanel, true);
	_PlacePanels();
}


// The whole tower, and only that
void
TowerWindow::_ShowFeast()
{
	fFeastWaits = false;
	_PutToolAway();
	_ShowGroup(-1);
	_ShowPanel(kInfoPanel, false);
	fTower->Pick(-1, -1, -1);
	int left = kCells;
	int right = 0;
	int top = 0;
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		left = std::min(left, room.x);
		right = std::max(right, room.x + room.Cells());
		top = std::max(top, room.floor + room.Floors());
	}
	const int people = world.Population();
	fTower->UnlockWorld();
	{
		BAutolock lock(fPanels[kFeastPanel]);
		fFeast->Set(fName, people);
	}
	if (fTower->Speed() > 1)
		_SetSpeed(1);
	_SetFront(kFeastPanel);
	// With some sky for the beams, and the street
	const BSize size = Bounds().Size();
	const float zoom = std::min(size.width / (right - left + 40.0f),
		size.height / ((top * 1.18f + 5) * kFloorMeters));
	const View view = { zoom, (left + right - size.width / zoom) / 2, -3 };
	_JumpTo(view);
}


// The frame that the explanation shows in the tower
BRect
TowerWindow::_SpotOnScreen()
{
	const View view = _Looks();
	const float high = fTower->Bounds().Height() + 1;
	const BRect spot(view.Left(fGuideSpot.x),
		view.Bottom(fGuideSpot.top + 1, (int)high),
		view.Left(fGuideSpot.x + fGuideSpot.cells),
		view.Bottom(fGuideSpot.floor, (int)high));
	return fTower->ConvertToScreen(spot);
}


// What the bars, the cards and the page leave of the tower
BRect
TowerWindow::_FreePlace(const BSize* sizes, const BPoint* places,
	float under)
{
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kEdge * unit);
	const float near = roundf(kNear * unit);
	BRect free = ConvertToScreen(Bounds()).InsetByCopy(gap, gap);
	free.top = under;
	free.bottom = places[kNamePanel].y - fTabAbove - near;
	if (fShows[kCardsPanel])
		free.bottom = std::min(free.bottom, places[kCardsPanel].y - near);
	if (fShows[kInfoPanel])
		free.right -= sizes[kInfoPanel].width + near;
	return free;
}


// Moves the tower so that the frame is in view beside the explanation, and
// from further away when there is too little room.
void
TowerWindow::_ShowSpot()
{
	if (fGuideSpot.cells <= 0 || !_IsShown(kGuidePanel) || !_IsHere())
		return;
	BRect frames[kPanels];
	BSize sizes[kPanels];
	BPoint places[kPanels];
	for (const int which : { kTopPanel, kDockPanel, kNamePanel, kCardsPanel,
			kInfoPanel, kGuidePanel }) {
		BAutolock lock(fPanels[which]);
		frames[which] = fPanels[which]->Frame();
		sizes[which] = frames[which].Size();
		places[which] = frames[which].LeftTop();
	}
	const float near = roundf(kNear * be_plain_font->Size() / 12);
	const BRect free = _FreePlace(sizes, places,
		frames[kTopPanel].bottom + near);
	const BRect spot = _SpotOnScreen();
	const BRect card = frames[kGuidePanel].InsetByCopy(-near, -near);
	if (free.Contains(spot) && !spot.Intersects(card))
		return;
	const BRect beside[] = {
		BRect(card.right, free.top, free.right, free.bottom),
		BRect(free.left, free.top, card.left, free.bottom),
		BRect(free.left, free.top, free.right, std::min(free.bottom,
			card.top))
	};
	const float wide = spot.Width() + 2 * near;
	const float high = spot.Height() + 2 * near;
	float best = 0;
	BRect room = free;
	for (const BRect& part : beside) {
		if (part.Width() <= 0 || part.Height() <= 0)
			continue;
		const float fits = std::min(1.0f, std::min(part.Width() / wide,
			part.Height() / high));
		if (fits > best) {
			best = fits;
			room = part;
		}
	}
	// Not so far away that nothing can be seen
	View view = _Looks();
	view.zoom *= std::max(0.3f, best);
	const BPoint middle = fTower->ConvertFromScreen(BPoint(
		(room.left + room.right) / 2, (room.top + room.bottom) / 2));
	view.x = fGuideSpot.x + fGuideSpot.cells / 2.0f - middle.x / view.zoom;
	view.floor = (fGuideSpot.floor + fGuideSpot.top + 1) / 2.0f
		- (fTower->Bounds().Height() + 1 - middle.y)
			/ (view.zoom * kFloorMeters);
	_JumpTo(view);
}


// The explanation goes on when the player did what it says.
void
TowerWindow::_UpdateGuide()
{
	fTower->LockWorld();
	World& world = fTower->TheWorld();
	const bool done = world.CheckGuide();
	const int step = world.GuideStep();
	const bool looks = step != fGuideStep || (step > 0 && fTurn % 4 == 0);
	GuideSpot spot = { 0, 0, 0, 0 };
	if (looks && step > 0)
		spot = world.TheGuideSpot();
	fTower->UnlockWorld();
	if (looks) {
		fTower->SetSpot(spot);
		fGuideSpot = spot;
	}
	if (done)
		_Sound(kSoundNews);
	const bool shows = step > 0 && !fShows[kPhotoPanel];
	if (step != fGuideStep) {
		fGuideStep = step;
		if (step > 0) {
			BAutolock lock(fPanels[kGuidePanel]);
			fGuide->SetStep(step);
		}
		BAutolock lock(fPanels[kDockPanel]);
		for (int i = 0; i < (int)fGroups.size(); i++)
			fGroups[i]->SetHinted(i == guide_group(step));
		lock.Unlock();
		if (shows && fShows[kGuidePanel]) {
			_PlacePanels();
			_ShowSpot();
		}
	}
	if (shows != fShows[kGuidePanel]) {
		_ShowPanel(kGuidePanel, shows);
		_PlacePanels();
		if (shows)
			_ShowSpot();
	}
	if (shows && _IsHere()) {
		// The player may have moved the tower under the explanation.
		const BRect now = _SpotOnScreen();
		if (now != fGuideFrame) {
			fGuideFrame = now;
			_PlacePanels();
		}
	}
}


// Black panels with white and yellow, for who needs more contrast
void
TowerWindow::_SetContrast(bool on)
{
	set_high_contrast(on);
	fTower->SetContrast(on);
	for (int i = 0; i < kPanels; i++) {
		BAutolock lock(fPanels[i]);
		fPanels[i]->Dress();
	}
	_PlacePanels();
}


// People or assignments, at the right
void
TowerWindow::_ShowList(uint32 what)
{
	_SetFront(-1);
	fTower->Pick(-1, -1, -1);
	{
		BAutolock lock(fPanels[kInfoPanel]);
		if (what == kMsgPeoplePage)
			fInfo->ShowPeople();
		else
			fInfo->ShowTasks();
	}
	const bool active = _IsActive();
	_ShowPage(true);
	if (what == kMsgPeoplePage && active) {
		// To type a name at once
		BAutolock lock(fPanels[kInfoPanel]);
		fPanels[kInfoPanel]->TakeKeyboard();
	}
}


// #pragma mark - the start screen


void
TowerWindow::_ShowStart()
{
	if (fAtStart || !_SaveOrAsk())
		return;
	_CloseName();
	_PutToolAway();
	bool before[kPanels];
	for (int i = 0; i < kPanels; i++)
		before[i] = _IsShown(i);
	fLastView = _Looks();
	fAtStart = true;
	fFront = -1;
	{
		BAutolock lock(fPanels[kInfoPanel]);
		fPanels[kInfoPanel]->ForgetPlace();
	}
	fTower->SetTitle(true);
	fTower->SetSpeed(1);
	fTower->SetShows(kShowAll);
	fNews.clear();
	fUnread = 0;
	_CountNews();
	SetTitle("TowerUp");
	_UpdateStart();
	_UpdatePanels(before);
	_TakeKeys();
}


// A tower of the player is there.
void
TowerWindow::_LeaveStart()
{
	if (!fAtStart) {
		_SetFront(-1);
		return;
	}
	bool before[kPanels];
	for (int i = 0; i < kPanels; i++)
		before[i] = _IsShown(i);
	fTower->SetTitle(false);
	_SetSpeed(1);
	_SetShows(kShowAll);
	// Last: until here nothing else shows a panel.
	fAtStart = false;
	fFront = -1;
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
			note = people_text(world.Population());
			note.Prepend(" \xC2\xB7 ");
			note.Prepend(stars_text(std::min(5, world.Stars())));
		}
	}
	BString label(B_TRANSLATE("Continue with %name%"));
	label.ReplaceFirst("%name%", fName);
	BAutolock lock(fPanels[kStartPanel]);
	fStartGroup->SetMarked(NULL);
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


// Below its button, or above it when there is no room
void
TowerWindow::_OpenMenu(BPopUpMenu* menu, BRect button)
{
	float height = 0;
	menu->GetPreferredSize(NULL, &height);
	BPoint where = button.LeftBottom() + BPoint(0, 2);
	if (where.y + height > BScreen(this).Frame().bottom)
		where.y = button.top - 3 - height;
	menu->Go(where, true, false, button, true);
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
		: _ScreenFrame(kDockPanel, fMore);
	_OpenMenu(menu, frame);
}


void
TowerWindow::_UpdateSound()
{
	if (IsMinimized() || (fAway && fPreferences.awayQuiet != 0)) {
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
	fSpeaker.Play(what, true, fTower->Speed() > 0);
}


void
TowerWindow::_Sound(OnceSound sound)
{
	if (!fAway || fPreferences.awayQuiet == 0) {
		fSpeaker.PlayOnce(sound,
			fPreferences.loud * fPreferences.loudTower / 10000.0f);
	}
}


// The person works in another program, or came back.
void
TowerWindow::_WatchAway()
{
	app_info info;
	// Without an answer nothing changes.
	if (be_roster->GetActiveAppInfo(&info) != B_OK)
		return;
	const bool away = info.team != be_app->Team();
	if (away == fAway)
		return;
	fAway = away;
	fTower->SetAway(away);
	if (away) {
		if (fPreferences.awayStops != 0 && !fAtStart
			&& fTower->Speed() > 0) {
			fAwaySpeed = fTower->Speed();
			_SetSpeed(0);
		}
	} else {
		if (fAwaySpeed > 0 && !fAtStart && fTower->Speed() == 0
			&& fFront != kNewPanel) {
			_SetSpeed(fAwaySpeed);
		}
		fAwaySpeed = 0;
	}
}


void
TowerWindow::_EndPanels()
{
	_CloseName();
	fHelp.SendMessage(B_QUIT_REQUESTED);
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
	{
		BAutolock lock(fPanels[kCardsPanel]);
		fPalette->ClearMark();
		if (group >= 0)
			fPalette->ShowGroup(group);
		if (group >= 0)
			fGroupName->SetText(BuildPalette::GroupName(group));
		const bool homes = BuildPalette::HasHomes(group);
		if (homes && fHomesHead->IsHidden(fHomesHead))
			fHomesHead->Show();
		else if (!homes && !fHomesHead->IsHidden(fHomesHead))
			fHomesHead->Hide();
	}
	{
		BAutolock lock(fPanels[kDockPanel]);
		for (int i = 0; i < (int)fGroups.size(); i++)
			fGroups[i]->SetValue(i == group);
	}
	_ShowPanel(kCardsPanel, group >= 0);
	_PlacePanels();
	if (group >= 0 && group == guide_group(fGuideStep))
		_ShowSpot();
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
	{
		// Another scale needs other pictures.
		BAutolock lock(fPanels[kCardsPanel]);
		if (!lock.IsLocked())
			return;
		fPalette->ForgetPictures();
	}
	if (fNormalFrame.IsValid()) {
		const BRect screen = BScreen(this).Frame();
		MoveTo(screen.LeftTop());
		ResizeTo(screen.Width(), screen.Height());
		_PlacePanels();
		return;
	}
	const bool grew = _SetLeastSize();
	BSize room;
	game_window_room(this, room);
	if (grew || Bounds().Width() > room.width || Bounds().Height() > room.height)
		keep_game_window_on_screen(this);
	_PlacePanels();
}


void
TowerWindow::WorkspaceActivated(int32 workspace, bool active)
{
	BWindow::WorkspaceActivated(workspace, active);
	fTower->SetHidden(!_IsHere());
}


void
TowerWindow::WorkspacesChanged(uint32 before, uint32 now)
{
	BWindow::WorkspacesChanged(before, now);
	fTower->SetHidden(!_IsHere());
}


void
TowerWindow::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	// It may have come back in another way than with Minimize().
	if (active) {
		fTower->SetHidden(false);
		// Nobody tells of another decorator, chosen in Appearance.
		fKnowsCorners = false;
		_PlacePanels();
	}
}


void
TowerWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	// Keys that a panel passes on
	if (message->what == B_KEY_DOWN && handler == this)
		handler = fTower;
	if (message->what == B_KEY_DOWN && handler == fTower && !fClosing
		&& fPanels[0] != NULL && _TakeKey(*message)) {
		return;
	}
	BWindow::DispatchMessage(message, handler);
}


// Every key that is not for the view of the tower. As in R5's other games the
// arrows go along what can be chosen, and Enter chooses it.
bool
TowerWindow::_TakeKey(const BMessage& message)
{
	const int32 held = message.GetInt32("modifiers", 0);
	if ((held & (B_COMMAND_KEY | B_CONTROL_KEY | B_OPTION_KEY)) != 0)
		return false;
	const int8 byte = message.GetInt8("byte", 0);
	const int32 key = message.GetInt32("key", 0);
	// Most keys do one thing for each press.
	const bool again = message.GetInt32("be:key_repeat", 0) > 0;
	if (fFront >= 0)
		return again || _TakeFrontKey(byte);
	if (fAtStart)
		return (byte == B_ENTER && again) || _TakeStartKey(byte);

	const bool looks = fTower->CurrentTool() == TowerView::kLook;
	bool marks;
	{
		BAutolock lock(fPanels[kCardsPanel]);
		marks = looks && fGroup >= 0 && fPalette->HasMark();
		if (marks && (byte == B_LEFT_ARROW || byte == B_RIGHT_ARROW)) {
			fPalette->MoveMark(byte == B_LEFT_ARROW ? -1 : 1);
			return true;
		}
	}
	if (byte == B_ESCAPE || byte == B_LEFT_ARROW || byte == B_RIGHT_ARROW)
		return false;
	// Also where the digits need Shift, but not a sign that zooms
	int group = byte >= '1' && byte <= '9' ? byte - '1' : -1;
	if (group < 0 && key >= kFirstDigitKey && key < kFirstDigitKey + 9
		&& byte != '-' && byte != '+' && byte != '=') {
		group = key - kFirstDigitKey;
	}
	if (group >= 0) {
		if (group >= BuildPalette::CountGroups() || again)
			return true;
		const bool closes = group == fGroup && marks;
		_PutToolAway();
		_ShowGroup(closes ? -1 : group);
		if (!closes) {
			BAutolock lock(fPanels[kCardsPanel]);
			fPalette->MoveMark(0);
		}
		return true;
	}

	uint32 what = 0;
	switch (byte) {
		case B_ENTER:
			if (marks) {
				BAutolock lock(fPanels[kCardsPanel]);
				// One that needs more stars stays marked.
				if (again)
					return true;
				fByKeys = fPalette->ChooseMarked();
				if (!fByKeys)
					_Sound(kSoundNo);
				return true;
			}
			if (is_choice(fTaskKind)) {
				what = (held & B_SHIFT_KEY) == 0 ? kMsgTaskMain
					: fTaskKind != kFireTask ? kMsgTaskOther : 0;
			} else if (!looks) {
				// The tower builds with it.
				return again;
			} else if (!again && fShows[kInfoPanel]) {
				BAutolock lock(fPanels[kInfoPanel]);
				fInfo->OpenChosen(false);
			}
			break;
		case B_SPACE:
			what = kMsgPause;
			break;
		case B_TAB:
			if (fShows[kInfoPanel]) {
				BAutolock lock(fPanels[kInfoPanel]);
				fPanels[kInfoPanel]->TakeKeyboard();
			}
			return true;
		case B_DELETE:
			what = kMsgRemoveTool;
			break;
		case B_FUNCTION_KEY:
			if (key != B_F10_KEY)
				return false;
			what = kMsgMore;
			break;
		case ',':
		case '.':
		{
			int step = 0;
			const int last = SpeedControl::kSpeeds - 1;
			while (step < last && kSpeedSteps[step] != fTower->Speed())
				step++;
			_SetSpeed(kSpeedSteps[std::max(0, std::min(last,
				step + (byte == ',' ? -1 : 1)))]);
			return true;
		}
		case 'n':
		case 'N':
			what = kMsgNewsList;
			break;
		case 's':
		case 'S':
			what = kMsgMood;
			break;
		case 'r':
		case 'R':
			what = kMsgRentView;
			break;
		case 'w':
		case 'W':
			what = kMsgWaitView;
			break;
		case 'f':
		case 'F':
			what = kMsgStatistics;
			break;
		case 'p':
		case 'P':
			what = kMsgPeoplePage;
			break;
		case 'a':
		case 'A':
			what = kMsgTasksPage;
			break;
		default:
			return false;
	}
	if (what == 0 || again)
		return true;
	// These say with their button whether it is on.
	IconButton* const button = what == kMsgRemoveTool ? fRemove
		: what == kMsgMood ? fMood
		: what == kMsgRentView ? fRent
		: what == kMsgWaitView ? fWait : NULL;
	if (button != NULL) {
		BAutolock lock(fPanels[kDockPanel]);
		button->SetValue(button->Value() == B_CONTROL_ON ? B_CONTROL_OFF
			: B_CONTROL_ON);
	}
	PostMessage(what);
	return true;
}


// While one panel is there alone
bool
TowerWindow::_TakeFrontKey(int8 byte)
{
	if (fFront == kSettingsPanel && (byte == B_ESCAPE || byte == B_ENTER)) {
		// On the page of the currency they are about that.
		BAutolock lock(fPanels[fFront]);
		if (fSettings->End(byte == B_ENTER) || byte == B_ENTER)
			return true;
	}
	if (byte == B_ESCAPE || (fFront == kFeastPanel && byte == B_ENTER)) {
		_SetFront(-1);
		return true;
	}
	BAutolock lock(fPanels[fFront]);
	if (byte == B_TAB)
		fPanels[fFront]->TakeKeyboard();
	else if (fFront == kStatsPanel) {
		if (byte == B_LEFT_ARROW || byte == B_RIGHT_ARROW)
			fStats->Turn(byte == B_LEFT_ARROW ? -1 : 1);
		else if (byte == 'f' || byte == 'F') {
			lock.Unlock();
			_SetFront(-1);
		}
	} else if (fFront == kSettingsPanel) {
		if (byte == B_LEFT_ARROW || byte == B_RIGHT_ARROW)
			fSettings->Turn(byte == B_LEFT_ARROW ? -1 : 1);
	} else if (fFront == kNewPanel && byte == B_ENTER)
		fNew->Create();
	return true;
}


bool
TowerWindow::_TakeStartKey(int8 byte)
{
	if (byte != B_UP_ARROW && byte != B_DOWN_ARROW && byte != B_ENTER)
		return true;
	BAutolock lock(fPanels[kStartPanel]);
	std::vector<BView*> buttons;
	find_navigable(fStartGroup, buttons);
	if (buttons.empty())
		return true;
	const auto found = std::find(buttons.begin(), buttons.end(),
		fStartGroup->Marked());
	if (byte == B_ENTER) {
		// The first, until the arrows chose another
		BButton* const button = dynamic_cast<BButton*>(
			found != buttons.end() ? *found : buttons.front());
		if (button != NULL)
			button->Invoke();
		return true;
	}
	int at = found == buttons.end() ? -1 : found - buttons.begin();
	at = std::max(0, std::min((int)buttons.size() - 1,
		at + (byte == B_UP_ARROW ? -1 : 1)));
	fStartGroup->SetMarked(buttons[at]);
	return true;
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
		if (getenv("TOWERUP_PANELS") != NULL) {
			BAutolock lock(fPanels[kInfoPanel]);
			fInfo->CheckPages();
		}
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
	_StartSaving();
	if (fPreferences.opensLast != 0 && !fName.IsEmpty())
		PostMessage(kMsgContinue);
}


void
TowerWindow::Minimize(bool minimize)
{
	BWindow::Minimize(minimize);
	fTower->SetHidden(!_IsHere());
	_UpdateSound();
}


bool
TowerWindow::QuitRequested()
{
	if (!fClosing) {
		const status_t status = _Save();
		if (status != B_OK) {
			BAlert* const alert = new BAlert("save", BString(
				B_TRANSLATE("The tower could not be saved. If you quit now, "
					"you lose everything since the last save."))
					<< "\n\n" << failure_text(status),
				B_TRANSLATE("Keep playing"), B_TRANSLATE("Quit"), NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			if (alert->Go() == 0)
				return false;
		}
		fClosing = true;
		fSpeaker.BeQuiet();
		const status_t kept = _SaveSettings();
		if (kept != B_OK) {
			BAlert* const alert = new BAlert("settings", BString(
				B_TRANSLATE("The settings of TowerUp could not be saved."))
					<< " " << failure_text(kept),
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
	Preferences chosen;
	int count;
	const PreferenceField* const fields = preference_fields(count);
	for (int i = 0; i < count; i++) {
		// Some were a switch before 1.5.
		bool on;
		int32 value;
		if (settings.FindInt32(fields[i].name, &value) == B_OK)
			chosen.*fields[i].member = value;
		else if (settings.FindBool(fields[i].name, &on) == B_OK)
			chosen.*fields[i].member = on ? 1 : 0;
	}
	chosen.ownSign = settings.GetString("currency sign",
		chosen.ownSign.c_str());
	chosen.ownRate = settings.GetDouble("currency rate", chosen.ownRate);
	if (!settings.GetBool("sound", true))
		chosen.loudTower = chosen.loudStreet = 0;
	if (!settings.GetBool("music", true))
		chosen.loudMusic = 0;
	set_preferences(chosen);
	_ShowMap(settings.GetBool("map", true));

	BRect frame;
	if (settings.FindRect("window frame", &frame) == B_OK && frame.IsValid()
		&& frame.Width() >= 200) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
		_SetLeastSize();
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
	_UsePreferences();
}


// Those that are other than before; all of them the first time
void
TowerWindow::_UsePreferences()
{
	const Preferences before = fPreferences;
	fPreferences = current_preferences();
	const Preferences& now = fPreferences;
	fTower->SetPreferences(now);
	const float loud = now.loud / 10000.0f;
	fSpeaker.SetLoud(loud * now.loudMusic, loud * now.loudTower,
		loud * now.loudStreet, now.weather != 0);
	if (!fStarted || now.card != before.card)
		fTower->SetUseCard(now.card != 0);
	if ((now.contrast != 0) != has_high_contrast())
		_SetContrast(now.contrast != 0);
	if (now.fullScreen != before.fullScreen)
		_SetFullScreen(now.fullScreen != 0);
	if (!fStarted)
		return;
	if (now.saveMinutes != before.saveMinutes)
		_StartSaving();
	_UpdateSound();
	// Amounts, lengths, times and names are in every panel.
	{
		BAutolock lock(fPanels[kCardsPanel]);
		fPalette->ShowPrices();
	}
	{
		BAutolock lock(fPanels[kInfoPanel]);
		if (!fAtStart)
			fInfo->ShowAgain();
	}
	_Update();
}


// Without a tab and a border, over the whole screen
void
TowerWindow::_SetFullScreen(bool on)
{
	if (on == fNormalFrame.IsValid())
		return;
	if (on) {
		fNormalFrame = Frame();
		const BRect screen = BScreen(this).Frame();
		SetLook(B_NO_BORDER_WINDOW_LOOK);
		SetFlags(Flags() | B_NOT_MOVABLE | B_NOT_RESIZABLE);
		MoveTo(screen.LeftTop());
		ResizeTo(screen.Width(), screen.Height());
	} else {
		const BRect frame = fNormalFrame;
		fNormalFrame = BRect();
		SetFlags(Flags() & ~(B_NOT_MOVABLE | B_NOT_RESIZABLE));
		SetLook(B_TITLED_WINDOW_LOOK);
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
		_SetLeastSize();
		keep_game_window_on_screen(this);
	}
	fKnowsCorners = false;
	_PlacePanels();
}


void
TowerWindow::_StartSaving()
{
	delete fSaveRunner;
	fSaveRunner = NULL;
	if (fPreferences.saveMinutes == 0)
		return;
	const BMessage save(kMsgSave);
	fSaveRunner = new BMessageRunner(BMessenger(this), &save,
		fPreferences.saveMinutes * 60 * 1000000LL);
}


status_t
TowerWindow::_SaveSettings()
{
	// Makes the folder that they are in
	BPath folder;
	const status_t status = towers_folder(folder);
	if (status != B_OK)
		return status;
	BMessage settings;
	settings.AddRect("window frame", fNormalFrame.IsValid() ? fNormalFrame
		: Frame());
	settings.AddString("tower", fName);
	settings.AddBool("map", fShowsMap);
	int count;
	const PreferenceField* const fields = preference_fields(count);
	for (int i = 0; i < count; i++)
		settings.AddInt32(fields[i].name, fPreferences.*fields[i].member);
	settings.AddString("currency sign", fPreferences.ownSign.c_str());
	settings.AddDouble("currency rate", fPreferences.ownRate);
	const View view = fAtStart ? fLastView : _Looks();
	settings.AddFloat("zoom", view.zoom);
	settings.AddFloat("left", view.x);
	settings.AddFloat("floor", view.floor);
	return save_game_settings(kSettings, settings, kFields,
		sizeof(kFields) / sizeof(kFields[0]));
}


// As at a scale of 1, so that it is the same on another screen
View
TowerWindow::_Looks()
{
	View view = fTower->Looks();
	view.zoom /= fTower->Scale();
	return view;
}


void
TowerWindow::_JumpTo(View view)
{
	view.zoom *= fTower->Scale();
	fTower->Jump(view);
}


status_t
TowerWindow::_Save()
{
	if (fAtStart)
		return B_OK;
	fTower->LockWorld();
	// An empty piece of ground is not worth a file.
	const bool any = fTower->TheWorld().Changes() > 0
		|| fTower->TheWorld().TopFloor() >= 0;
	const std::string data = any ? fTower->TheWorld().Save()
		: std::string();
	fTower->UnlockWorld();
	if (!any)
		return B_OK;
	// Never in the place of a good file what could not be opened again
	World again;
	if (!again.Load(data))
		return B_BAD_DATA;
	const status_t status = save_tower(fName, data);
	// The tower itself is safe, also when this one does not fit.
	if (status == B_OK)
		keep_copy(fName, data, fPreferences.copies);
	return status;
}


// Before this tower goes away; false to stay with it
bool
TowerWindow::_SaveOrAsk()
{
	const status_t status = _Save();
	if (status == B_OK)
		return true;
	BAlert* const alert = new BAlert("save", BString(
		B_TRANSLATE("The tower could not be saved.")) << " "
			<< failure_text(status),
		B_TRANSLATE("Keep playing"), B_TRANSLATE("Don't save"),
		NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	return alert->Go() == 1;
}


void
TowerWindow::_Warn(const BString& text)
{
	BAlert* const alert = new BAlert("warning", text, B_TRANSLATE("OK"),
		NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go(NULL);
}


// Rooms that nobody could reach any more are easily overlooked.
void
TowerWindow::_AskRemove(const BMessage& about)
{
	if (fRemoveAlert.IsValid()) {
		_TakeKeys();
		return;
	}
	BString what;
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Room* const room = world.FindRoom(about.GetInt32("room", -1));
	const Lift* const lift = world.FindLift(about.GetInt32("lift", -1));
	if (room != NULL)
		what = full_name(*room);
	else if (lift != NULL)
		what = lift_name(lift->kind);
	fTower->UnlockWorld();
	if (what.IsEmpty())
		return;
	BString text(B_TRANSLATE("Demolish %name%?"));
	text.ReplaceFirst("%name%", what);
	BMessage* const message = new BMessage(about);
	message->what = kMsgRemoveAnyway;
	BAlert* const alert = new BAlert("demolish", text, B_TRANSLATE("Cancel"),
		B_TRANSLATE("Demolish"));
	alert->SetShortcut(0, B_ESCAPE);
	fRemoveAlert = BMessenger(alert);
	alert->Go(new BInvoker(message, this));
	_TakeKeys();
}


// To an earlier save; the tower as it is now becomes one of those.
void
TowerWindow::_GoBack(const BString& path)
{
	if (fAtStart)
		return;
	std::string data;
	World world;
	const status_t status = load_tower_file(path, data);
	if (status != B_OK || !world.Load(data)) {
		_Warn(BString(B_TRANSLATE("That save can't be opened.")) << " "
			<< failure_text(status != B_OK ? status : B_BAD_DATA));
		return;
	}
	if (_SaveOrAsk() && _Open(fName, &data))
		PostMessage(kMsgSave);
}


void
TowerWindow::_AskCutOff(const BMessage& about)
{
	// One at a time, also when several stops are wiped off
	if (fCutOffAlert.IsValid())
		return;
	static CountFormat format(B_TRANSLATE("{0, plural, "
		"one{Then nobody can reach # room any more.} "
		"other{Then nobody can reach # rooms any more.}}"));
	const int32 rooms = about.GetInt32("rooms", 0);
	BString text;
	if (format.Format(text, rooms) != B_OK)
		text << rooms;
	BMessage* const message = new BMessage(about);
	message->what = kMsgCutOffAnyway;
	BAlert* const alert = new BAlert("cut off", text, B_TRANSLATE("Cancel"),
		about.HasInt32("floor") ? B_TRANSLATE("Remove stop")
			: B_TRANSLATE("Make shorter"), NULL, B_WIDTH_AS_USUAL,
		B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	fCutOffAlert = BMessenger(alert);
	alert->Go(new BInvoker(message, this));
}


void
TowerWindow::_CloseName()
{
	fNameWindow.SendMessage(B_QUIT_REQUESTED);
	fNameWindow = BMessenger();
}


// Another window of the game that is open already comes to the front.
static bool
show_again(const BMessenger& window)
{
	if (!window.LockTarget())
		return false;
	BLooper* looper = NULL;
	window.Target(&looper);
	BWindow* const open = dynamic_cast<BWindow*>(looper);
	if (open != NULL)
		open->Activate();
	looper->Unlock();
	return open != NULL;
}


void
TowerWindow::_Rename(const BString& name)
{
	fName = name;
	BString title(name);
	title << " \xE2\x80\x93 TowerUp";
	SetTitle(title);
	{
		BAutolock lock(fPanels[kInfoPanel]);
		fInfo->SetTowerName(name);
	}
	BAutolock lock(fPanels[kStatsPanel]);
	fPanels[kStatsPanel]->SetTitle(name);
}


void
TowerWindow::_ShowMap(bool shows)
{
	if (shows == fShowsMap)
		return;
	fShowsMap = shows;
	// _FitFigures() puts it there, if there is room.
	fFigureRoom = -1;
}


bool
TowerWindow::_Open(const BString& name, const std::string* saved)
{
	std::string data(saved != NULL ? *saved : std::string());
	World* const world = new World();
	bool mended = false;
	if ((saved == NULL && load_tower(name, data) != B_OK)
		|| !world->Load(data, &mended)) {
		delete world;
		BString text(B_TRANSLATE("The tower %name% can't be opened. Its file "
			"was not changed."));
		text.ReplaceFirst("%name%", name);
		_Warn(text);
		return false;
	}
	// Where it was left, if that is known
	const View view = fAtStart && name == fName && fLastView.zoom > 0
		? fLastView : _FirstView();
	_CloseName();
	// The file as it was is never lost: there is a copy of it, or else the
	// repaired tower gets another name.
	BString kept(name);
	BString repaired;
	if (mended) {
		BPath folder;
		if (keep_old_tower(name, data, folder) == B_OK) {
			repaired = B_TRANSLATE("The tower %name% was damaged and has been "
				"repaired. A copy of the old file is in %folder%.");
			repaired.ReplaceFirst("%folder%", folder.Path());
		} else {
			kept = free_tower_name(name);
			repaired = B_TRANSLATE("The tower %name% was damaged and has been "
				"repaired. The old file stays as it is. The repaired tower "
				"is called %new%.");
			repaired.ReplaceFirst("%new%", kept);
		}
		repaired.ReplaceFirst("%name%", name);
	}
	fTower->SetWorld(world);
	_LeaveStart();
	_SetShows(kShowAll);
	_JumpTo(view);
	_Rename(kept);
	fNews.clear();
	fUnread = 0;
	_CountNews();
	_Pick(-1, -1, -1);
	_PutToolAway();
	if (!repaired.IsEmpty())
		_Warn(repaired);
	return true;
}


// A file that was opened in Tracker
void
TowerWindow::_OpenFile(const entry_ref& ref)
{
	BString name = tower_name_of(ref);
	if (name.IsEmpty()) {
		// From elsewhere: the game keeps a tower of its own from it.
		std::string data;
		World world;
		status_t status = load_tower_file(BPath(&ref).Path(), data);
		if (status == B_OK && world.Load(data)) {
			name = ref.name;
			if (name.EndsWith(".tower"))
				name.Truncate(name.Length() - strlen(".tower"));
			name = free_tower_name(name);
			status = save_tower(name, data);
			if (status != B_OK) {
				_Warn(BString(B_TRANSLATE("The tower could not be saved."))
					<< " " << failure_text(status));
				return;
			}
		} else {
			BString text(B_TRANSLATE("The tower %name% can't be opened. Its "
				"file was not changed."));
			text.ReplaceFirst("%name%", ref.name);
			_Warn(text);
			return;
		}
	}
	if ((fAtStart || name != fName) && _SaveOrAsk())
		_Open(name);
}


// The street, with room below it for all that is at the lower edge
View
TowerWindow::_FirstView()
{
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kEdge * unit);
	const BSize most = Bounds().InsetByCopy(gap, gap).Size();
	BSize sizes[kPanels];
	for (const int which : { kDockPanel, kNamePanel, kCardsPanel }) {
		BAutolock lock(fPanels[which]);
		if (which == kCardsPanel)
			fPalette->ShowGroup(0);
		if (which == kCardsPanel)
			_FitCards(most);
		else if (which == kDockPanel)
			_FitFigures(Bounds().Width());
		sizes[which] = fPanels[which]->WantedSize(most);
		if (which == kCardsPanel && fGroup > 0)
			fPalette->ShowGroup(fGroup);
	}
	BPoint places[kPanels];
	_PlaceLower(sizes, places);
	// With some ground above the cards, and in a low window some sky
	const float below = std::min(Bounds().Height() * 0.75f,
		ConvertToScreen(Bounds()).bottom - places[kCardsPanel].y + 24 * unit);
	const float deep = below / kFirstZoom / kFloorMeters;
	const View view = { kFirstZoom, 88, -deep };
	return view;
}


void
TowerWindow::_StartNew(const BMessage& how)
{
	const BString name = free_tower_name(how.GetString("name", ""));
	set_copies_aside(name);
	fPreferences.tasks = how.GetBool("tasks", true) ? 1 : 0;
	fPreferences.guide = how.GetBool("guide", true) ? 1 : 0;
	set_preferences(fPreferences);
	const int site = how.GetInt32("site", kCitySite);
	const int game = how.GetInt32("game", kNormalGame);
	World* const world = new World((uint32_t)system_time(),
		(Site)std::max(0, std::min(kSites - 1, site)),
		(GameKind)std::max(0, std::min(kGameKinds - 1, game)),
		fPreferences.tasks != 0);
	world->SetGuide(fPreferences.guide);
	_CloseName();
	fTower->SetWorld(world);
	_LeaveStart();
	_SetShows(kShowAll);
	_JumpTo(_FirstView());
	_Rename(name);
	fNews.clear();
	fUnread = 0;
	_CountNews();
	_Pick(-1, -1, -1);
	// The explanation needs the room.
	if (fPreferences.guide != 0)
		_ShowPanel(kInfoPanel, false);
	else
		_ShowTowerPage();
	_PutToolAway();
	_ShowGroup(-1);
	_SetSpeed(1);
}


// #pragma mark - the texts


void
TowerWindow::_Update()
{
	if (fClosing || fAtStart)
		return;
	fTurn++;
	BString values[kFigures];
	BString notes[kFigures];		// below the values
	BString tips[kFigures];
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	values[kTimeFigure] = time_text(world.Minute());
	const char* const day = world.IsWeekend() ? B_TRANSLATE("Weekend")
		: B_TRANSLATE("Workday");
	notes[kTimeFigure] << day << " \xC2\xB7 "
		<< season_name(world.TheSeason());
	tips[kTimeFigure] << day << " \xC2\xB7 " << day_text(world);
	values[kMoneyFigure] = world.Game() == kFreeGame
		? BString(B_TRANSLATE_COMMENT("Endless", "how much money there is"))
		: money_text(world.Money());
	notes[kMoneyFigure] = B_TRANSLATE_COMMENT("Season %money%",
		"earned in it");
	tips[kMoneyFigure] = B_TRANSLATE("This season %money%");
	for (BString* const text : { &notes[kMoneyFigure], &tips[kMoneyFigure] }) {
		text->ReplaceFirst("%money%",
			money_text(world.ThisQuarter().Total()));
	}
	values[kPeopleFigure] = people_text(world.Population());
	if (world.Stars() < 6) {
		notes[kPeopleFigure] = B_TRANSLATE("Next star at %number%");
		notes[kPeopleFigure].ReplaceFirst("%number%",
			number_text(world.PeopleFor(world.Stars() + 1)));
	} else
		notes[kPeopleFigure] = B_TRANSLATE("A true Tower");
	const int stars = std::min(5, world.Stars());
	values[kStarsFigure] = stars_text(stars);
	notes[kStarsFigure] << weather_name(world.TheWeather()) << " \xC2\xB7 "
		<< degrees_text(world.Temperature());
	tips[kPeopleFigure] = tips[kStarsFigure] = notes[kPeopleFigure];
	const bool night = world.Minute() < 6 * 60 || world.Minute() > 21 * 60;
	const Weather weather = world.TheWeather();
	const IconName sky = weather == kRain ? kIconRain : weather == kSnow
		? kIconSnow : weather == kCloudy ? kIconCloudy : night ? kIconNight
		: kIconClear;
	const bool undo = world.CanUndo();
	const bool redo = world.CanRedo();
	const int broken = world.BrokenLift();
	if (broken < 0)
		fLeftLift = -1;
	const int task = world.IsThreatened() ? kThreatTask
		: world.FireCount() > 0 ? world.IsFighting() ? kFightTask
			: world.CanCallBrigade() ? kFireTask : kCalledTask
		: broken >= 0 && broken != fLeftLift ? kLiftTask : kNoTask;
	BString note;
	if (task == kLiftTask) {
		note = B_TRANSLATE("It runs again at %time%.");
		note.ReplaceFirst("%time%", time_text(World::MinuteOf(
			world.FindLift(broken)->broken)));
	}
	const int money = task == kThreatTask ? world.ThreatMoney()
		: task == kFireTask ? world.BrigadeCost()
		: task == kLiftTask ? World::RepairCost() : 0;
	fTower->UnlockWorld();

	{
		BAutolock lock(fPanels[kDockPanel]);
		bool wider = false;
		for (int i = 0; i < kFigures; i++) {
			if (values[i] != fValues[i]->Text())
				fValues[i]->SetText(values[i]);
			if (notes[i] != fNotes[i]->Text())
				fNotes[i]->SetText(notes[i]);
			if (tips[i] != fTips[i]) {
				fTips[i] = tips[i];
				fValues[i]->SetToolTip(tips[i]);
				fNotes[i]->SetToolTip(tips[i]);
				fFigureIcons[i]->SetToolTip(tips[i]);
			}
			wider = _WidenFigure(i) || wider;
		}
		fFigureIcons[kStarsFigure]->SetIcon(sky);
		if (wider) {
			fFigureRoom = -1;
			PostMessage(kMsgPanelSized);
		}
	}
	{
		BAutolock lock(fPanels[kDockPanel]);
		if (fUndo->IsEnabled() != undo)
			fUndo->SetEnabled(undo);
		if (fRedo->IsEnabled() != redo)
			fRedo->SetEnabled(redo);
	}
	_UpdateTask(task, money, note);
	_UpdateGuide();
	if (fShows[kDonePanel] && system_time() >= fDoneUntil)
		_ShowPanel(kDonePanel, false);
	if (fFeastWaits && fFront < 0 && !is_choice(fTaskKind)
		&& !fShows[kPhotoPanel]) {
		_ShowFeast();
	}

	// What it costs, or the last news for a while
	if (!fHover.IsEmpty())
		_SetLine(fHover);
	else if (system_time() >= fHoverUntil) {
		_SetLine(fNews.empty() || system_time() >= fNewsUntil ? BString()
			: fNews.front().text);
	}

	{
		BAutolock lock(fPanels[kCardsPanel]);
		fPalette->SetStars(stars);
		if (!fPalette->HasPictures() && fTower->Pictures() != NULL) {
			float scale = 1;
			if (r5_window_scale(this, &scale) != B_OK || scale <= 0)
				scale = 1;
			fTower->LockWorld();
			fPalette->SetPictures(*fTower->Pictures(), scale);
			fTower->UnlockWorld();
		}
	}
	if (fFront == kStatsPanel) {
		if (fTurn % 2 == 0) {
			BAutolock lock(fPanels[kStatsPanel]);
			fStats->Refresh();
		}
		return;
	}
	if (fShows[kInfoPanel]) {
		BAutolock lock(fPanels[kInfoPanel]);
		fInfo->Refresh();
	}
	if (fShowsMap && fTurn % 2 == 0) {
		BAutolock lock(fPanels[kDockPanel]);
		fMap->Refresh();
	}
}


void
TowerWindow::_SetLine(const BString& text)
{
	{
		BAutolock lock(fPanels[kNewsPanel]);
		if (text == fLine->Text() && fShows[kNewsPanel] == !text.IsEmpty())
			return;
		// It keeps its words while it goes away.
		if (!text.IsEmpty())
			fLine->SetText(text);
	}
	if (fShows[kNewsPanel] == !text.IsEmpty())
		_PlacePanels();
	else
		_ShowPanel(kNewsPanel, !text.IsEmpty());
}


// A fire or a threat asks for a choice.
void
TowerWindow::_UpdateTask(int task, int money, const BString& note)
{
	if (task == fTaskKind)
		return;
	fTaskKind = task;
	if (fTaskSpeed > 0) {
		// Something was chosen.
		if (fTower->Speed() == 0)
			_SetSpeed(fTaskSpeed);
		fTaskSpeed = 0;
	}
	if (task == kNoTask) {
		_ShowPanel(kTaskPanel, false);
		return;
	}
	{
		BAutolock lock(fPanels[kTaskPanel]);
		fTaskIcon->SetIcon(task == kThreatTask ? kIconThreat
			: task == kLiftTask ? kIconUnreachable : kIconFire);
		fTaskNote->SetText(note);
		BString text;
		if (task == kFireTask) {
			fTaskText->SetText(B_TRANSLATE("Fire in the tower!"));
			text = B_TRANSLATE("Call the fire department, %money%");
			text.ReplaceFirst("%money%", money_text(money));
			fTaskMain->SetLabel(text);
		} else if (task == kCalledTask) {
			fTaskText->SetText(B_TRANSLATE("Help is coming."));
		} else if (task == kFightTask) {
			fTaskText->SetText(B_TRANSLATE("Putting out the fire."));
		} else if (task == kLiftTask) {
			fTaskText->SetText(B_TRANSLATE("Elevator out of order!"));
			text = B_TRANSLATE("Repair now, %money%");
			text.ReplaceFirst("%money%", money_text(money));
			fTaskMain->SetLabel(text);
			fTaskOther->SetLabel(B_TRANSLATE("Wait"));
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
		show(fTaskMain, is_choice(task));
		show(fTaskOther, task == kThreatTask || task == kLiftTask);
		show(fTaskNote, !note.IsEmpty());
	}
	_ShowPanel(kTaskPanel, true);
	_PlacePanels();
	if (is_choice(task)) {
		// It cannot wait for the statistics.
		if (fFront >= 0)
			_SetFront(-1);
		_Sound(task == kLiftTask ? kSoundStopped : kSoundAlarm);
		// Time to think
		if (task != kLiftTask && fPreferences.fireStops != 0) {
			if (fTower->Speed() > 0) {
				fTaskSpeed = 1;
				_SetSpeed(0);
			}
		} else if (fTower->Speed() > 1)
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
	BString done;
	int64_t reward = 0;
	int found = -1;
	for (const News& news : all) {
		OldNews item;
		if (!news_text(world, news, item.text))
			continue;
		item.room = news.room;
		item.person = news.person;
		item.lift = news.kind == kNewsLiftStopped
			|| news.kind == kNewsLiftRuns ? news.value : -1;
		fNews.push_front(item);
		fNewsUntil = system_time() + kNewsTime;
		fUnread++;
		switch (news.kind) {
			case kNewsStar:
				sound = std::max(sound, (int)kSoundStar);
				break;
			case kNewsTower:
				sound = kSoundFeast;
				fFeastWaits = true;
				break;
			case kNewsTaskDone:
				done = item.text;
				reward = news.money;
				sound = std::max(sound, (int)kSoundMoney);
				break;
			case kNewsCharacter:
			case kNewsFeast:
			case kNewsQuarter:
			case kNewsTreasure:
			case kNewsWishDone:
			case kNewsJudgeHappy:
				sound = std::max(sound, (int)kSoundMoney);
				break;
			case kNewsFind:
				found = news.room;
				sound = std::max(sound, (int)kSoundStar);
				break;
			case kNewsWish:
			case kNewsPet:
			case kNewsPlanDone:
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
	_CountNews();
	if (sound >= 0 && (fPreferences.loudNews != 0 || sound == kSoundFeast))
		_Sound((OnceSound)sound);
	if (!done.IsEmpty())
		_ShowDone(done, reward);
	// It is beside where they dig, so the view stays as it is.
	if (found >= 0)
		_Pick(found, -1, -1);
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


// How many messages nobody has seen in the list
void
TowerWindow::_CountNews()
{
	BAutolock lock(fPanels[kDockPanel]);
	if (lock.IsLocked())
		fNewsButton->SetCount(fUnread);
}


void
TowerWindow::_ShowNews()
{
	fUnread = 0;
	_CountNews();
	fNewsUntil = 0;
	BPopUpMenu* const menu = new BPopUpMenu("news", false, false);
	for (const OldNews& news : fNews) {
		BMessage* const message = new BMessage(kMsgShow);
		if (news.person >= 0)
			message->AddInt32("person", news.person);
		else if (news.room >= 0)
			message->AddInt32("room", news.room);
		else if (news.lift >= 0)
			message->AddInt32("lift", news.lift);
		BMenuItem* const item = new BMenuItem(news.text, message);
		item->SetEnabled(news.person >= 0 || news.room >= 0
			|| news.lift >= 0);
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
	// When there is little room, without the oldest news
	const BRect frame = _ScreenFrame(kDockPanel, fNewsButton);
	const float room = frame.top - BScreen(this).Frame().top
		- roundf(kNear * be_plain_font->Size() / 12);
	float height = 0;
	menu->GetPreferredSize(NULL, &height);
	while (height > room && menu->CountItems() > 1) {
		delete menu->RemoveItem(menu->CountItems() - 1);
		menu->GetPreferredSize(NULL, &height);
	}
	_OpenMenu(menu, frame);
}


void
TowerWindow::_ShowMore()
{
	BPopUpMenu* const menu = new BPopUpMenu("more", false, false);
	BMenuItem* const undo = new BMenuItem(B_TRANSLATE("Undo"),
		new BMessage(kMsgUndo), 'Z');
	fTower->LockWorld();
	undo->SetEnabled(fTower->TheWorld().CanUndo());
	BMenuItem* const redo = new BMenuItem(B_TRANSLATE("Redo"),
		new BMessage(kMsgRedo), 'Z', B_SHIFT_KEY);
	redo->SetEnabled(fTower->TheWorld().CanRedo());
	fTower->UnlockWorld();
	menu->AddItem(undo);
	menu->AddItem(redo);
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("New tower" B_UTF8_ELLIPSIS),
		new BMessage(kMsgNew), 'N'));
	menu->AddItem(_MakeTowersMenu());
	BMenu* const copies = new BMenu(B_TRANSLATE("Go back to"));
	for (const TowerCopy& copy : tower_copies(fName)) {
		struct tm when;
		localtime_r(&copy.time, &when);
		BMessage* const back = new BMessage(kMsgGoBack);
		back->AddString("path", copy.path.Path());
		copies->AddItem(new BMenuItem(BString(date_text(when.tm_mday,
				when.tm_mon + 1, when.tm_year + 1900,
				fPreferences.dates).c_str()) << "  "
			<< time_text(when.tm_hour * 60 + when.tm_min), back));
	}
	copies->SetEnabled(copies->CountItems() > 0);
	copies->SetTargetForItems(this);
	menu->AddItem(copies);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Rename" B_UTF8_ELLIPSIS),
		new BMessage(kMsgRenameTower)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Show files"),
		new BMessage(kMsgFolder)));
	menu->AddItem(new BMenuItem(
		B_TRANSLATE("Picture of the tower" B_UTF8_ELLIPSIS),
		new BMessage(kMsgPhoto)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Start screen"),
		new BMessage(kMsgStart)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Zoom in"),
		new BMessage(kMsgZoomIn), '+'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Zoom out"),
		new BMessage(kMsgZoomOut), '-'));
	BMenuItem* const map = new BMenuItem(B_TRANSLATE("Map"),
		new BMessage(kMsgMap), 'M');
	map->SetMarked(fShowsMap && fMapFits);
	map->SetEnabled(fMapFits);
	menu->AddItem(map);
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Statistics"),
		new BMessage(kMsgStatistics)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("People"),
		new BMessage(kMsgPeoplePage), 'F'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Assignments"),
		new BMessage(kMsgTasksPage)));
	menu->AddSeparatorItem();
	BMenuItem* const full = new BMenuItem(B_TRANSLATE("Full screen"),
		new BMessage(kMsgFullScreen));
	full->SetMarked(fPreferences.fullScreen != 0);
	menu->AddItem(full);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Settings" B_UTF8_ELLIPSIS),
		new BMessage(kMsgSettings), ','));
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
	const BRect frame = _ScreenFrame(kDockPanel, fMore);
	_OpenMenu(menu, frame);
}


// The text about the keyboard in the help
static const int kKeysHelp = 7;


void
TowerWindow::_ShowHelp(int part)
{
	static const struct {
		const char*	title;
		const char*	text;
	} kTexts[] = {
		{ B_TRANSLATE_MARK("Start building"),
			B_TRANSLATE_MARK("Drag a lobby along the street. Put offices and "
				"condos above it. Then add stairs and elevators, so people "
				"can get there. The builders need a few hours for a room. An "
				"elevator can get longer later: drag its top or bottom.") },
		{ B_TRANSLATE_MARK("Move something"),
			B_TRANSLATE_MARK("Click a room, then Move. It costs a tenth of "
				"the price. The people and the name come along.") },
		{ B_TRANSLATE_MARK("Look around"),
			B_TRANSLATE_MARK("Drag to look around, scroll to zoom. Click "
				"anything to see how it is doing. You can follow a person "
				"all day long.") },
		{ B_TRANSLATE_MARK("Earn stars"),
			B_TRANSLATE_MARK("More people, more stars. Every star gives you "
				"new things to build. Most stars also need a certain room: "
				"click the numbers on the bar. Above floor 40 the tower gets "
				"narrower and building gets more expensive.") },
		{ B_TRANSLATE_MARK("Keep everyone happy"),
			B_TRANSLATE_MARK("People hate waiting for the elevator. Condos "
				"and hotel rooms need quiet. Hotel rooms need housekeeping, "
				"and housekeeping needs a service elevator.") },
		{ B_TRANSLATE_MARK("Underground"),
			B_TRANSLATE_MARK("Your metro station can get a hall, a longer "
				"platform and a second track. A shopping passage takes "
				"travelers past your shops. Elevators can break down after a "
				"year, unless you have a machine room.") },
		{ B_TRANSLATE_MARK("Energy"),
			B_TRANSLATE_MARK("Heating costs money in winter, cooling in "
				"summer. Solar panels do best in summer, wind turbines in "
				"winter. You sell what is left over.") },
		{ B_TRANSLATE_MARK("Keyboard"),
			B_TRANSLATE_MARK("1 to 7 open a group. The arrow keys pick a "
				"card and Enter takes it. Then the arrow keys move it "
				"through the tower and Enter builds it. For a lobby or an "
				"elevator, press Enter at both ends. "
				"Delete demolishes and Esc puts the tool away. Space is "
				"pause, comma slower and period faster. "
				"F shows the statistics, P people, A assignments, N the "
				"news, S satisfaction, R rents, W where people wait and F10 "
				"the menu. "
				"Tab goes to the panel on the right.") },
		{ B_TRANSLATE_MARK("Assignments and guests"),
			B_TRANSLATE_MARK("You always have three assignments, and all of "
				"them pay. Some guests come back and want something from "
				"you. Read the reviews on the page of a room.") }
	};
	const size_t count = sizeof(kTexts) / sizeof(kTexts[0]);
	static_assert(kKeysHelp < count, "the keys are one of them");
	HelpText texts[count];
	for (size_t i = 0; i < count; i++) {
		texts[i].title = B_TRANSLATE_NOCOLLECT(kTexts[i].title);
		texts[i].text = B_TRANSLATE_NOCOLLECT(kTexts[i].text);
	}
	if (!show_again(fHelp)) {
		HelpWindow* const help = new HelpWindow(Frame(), texts, count, this);
		fHelp = BMessenger(help);
		help->Show();
	}
	if (part <= 0 || !fHelp.LockTarget())
		return;
	BLooper* looper = NULL;
	fHelp.Target(&looper);
	HelpWindow* const open = dynamic_cast<HelpWindow*>(looper);
	if (open != NULL)
		open->ShowPart(part);
	looper->Unlock();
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
	_ShowPage(shows);
}


// Also when it was there with something else: a click on the tower took the
// yellow tab away.
void
TowerWindow::_ShowPage(bool shows)
{
	const bool was = fShows[kInfoPanel];
	_ShowPanel(kInfoPanel, shows);
	if (was && shows && _IsActive() && fFront < 0 && !fAtStart)
		_TakeKeys();
}


void
TowerWindow::_ShowTowerPage()
{
	fTower->Pick(-1, -1, -1);
	{
		BAutolock lock(fPanels[kInfoPanel]);
		fInfo->ShowTower();
	}
	_ShowPage(true);
}


// Someone or something in the news or the panel
void
TowerWindow::_GoTo(const BMessage& message)
{
	const int id = message.GetInt32("room", -1);
	const int who = message.GetInt32("person", -1);
	const int shaft = message.GetInt32("lift", -1);
	float x = -1;
	float floor = 0;
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Room* const room = world.FindRoom(id);
	const bool person = world.FindPerson(who) != NULL
		|| world.FindPet(who) != NULL;
	const Lift* const lift = world.FindLift(shaft);
	if (room != NULL) {
		x = room->x + room->Cells() / 2.0f;
		floor = room->floor + 0.5f;
	} else if (person) {
		// Where he or she is drawn, or in a lift
		if (fTower->PlaceOf(who, x, floor))
			floor += 0.5f;
	} else if (lift != NULL) {
		x = lift->x + 1;
		floor = (lift->bottom + lift->top + 1) / 2.0f;
	}
	fTower->UnlockWorld();
	if (room == NULL && !person && lift == NULL)
		return;
	_SetFront(-1);
	if (x >= 0)
		fTower->LookAt(x, floor);
	_Pick(room != NULL ? id : -1, lift != NULL ? shaft : -1,
		person ? who : -1);
	if (person && message.GetBool("follow", false))
		fTower->Follow(who);
}


void
TowerWindow::_SetSpeed(int speed)
{
	fTower->SetSpeed(speed);
	BAutolock lock(fPanels[kTopPanel]);
	for (int i = 0; i < SpeedControl::kSpeeds; i++) {
		if (kSpeedSteps[i] == speed)
			fSpeeds->SetValue(i);
	}
}


void
TowerWindow::_PutToolAway()
{
	_SetTool(TowerView::kLook);
	_ChooseNothing();
	_ClosePhoto();
	fHover = "";
}


// The bar about moving is there as long as that is the tool.
void
TowerWindow::_SetTool(int tool, int kind, int look, bool rented)
{
	fTower->SetTool((TowerView::Tool)tool, kind, look, rented);
	fMoving = tool == TowerView::kMoveRoom ? kind : -1;
	_ShowPanel(kMovePanel, fMoving >= 0);
}


// What the player took from the cards
void
TowerWindow::_UseChosen()
{
	const bool lift = fChosen.GetBool("lift", false);
	const int32 kind = fChosen.GetInt32("kind", 0);
	bool rented;
	{
		BAutolock lock(fPanels[kCardsPanel]);
		rented = !lift && is_home((RoomKind)kind) && fPalette->IsRented();
	}
	_SetTool(lift ? TowerView::kBuildLift : TowerView::kBuildRoom, kind,
		fChosen.GetInt32("look", -1), rented);
	if (fByKeys)
		fTower->StartKeys();
	fByKeys = false;
}


void
TowerWindow::_StartMove(int id)
{
	BString text(B_TRANSLATE("Move %room%, %money%"));
	fTower->LockWorld();
	const Room* const room = fTower->TheWorld().FindRoom(id);
	const bool can = room != NULL && fTower->TheWorld().CanMove(*room);
	if (can) {
		text.ReplaceFirst("%room%", full_name(*room));
		text.ReplaceFirst("%money%",
			money_text(World::MoveCost(*room, room->floor)));
	}
	fTower->UnlockWorld();
	if (!can) {
		_Sound(kSoundNo);
		return;
	}
	_PutToolAway();
	_ShowGroup(-1);
	{
		BAutolock lock(fPanels[kMovePanel]);
		fMoveText->SetText(text);
	}
	fTower->Pick(-1, -1, -1);
	_ShowPanel(kInfoPanel, false);
	_SetTool(TowerView::kMoveRoom, id);
	_PlacePanels();
}


// Its page comes back, where it is now.
void
TowerWindow::_EndMove()
{
	const int room = fMoving;
	_PutToolAway();
	fTower->LockWorld();
	const bool there = fTower->TheWorld().FindRoom(room) != NULL;
	fTower->UnlockWorld();
	if (there)
		_Pick(room, -1, -1);
}


void
TowerWindow::_ShowPhoto()
{
	if (fShows[kPhotoPanel])
		return;
	_PutToolAway();
	_ShowGroup(-1);
	fTower->Pick(-1, -1, -1);
	_ShowPanel(kInfoPanel, false);
	_ShowPanel(kPhotoPanel, true);
	BAutolock lock(fPanels[kPhotoPanel]);
	fPhoto->Start(fName);
}


void
TowerWindow::_ClosePhoto()
{
	if (!fShows[kPhotoPanel])
		return;
	if (fSavePanel != NULL)
		fSavePanel->Hide();
	_ShowPanel(kPhotoPanel, false);
	BAutolock lock(fPanels[kPhotoPanel]);
	fPhoto->Stop();
}


// A file for the picture, first in the player's own folder for them
void
TowerWindow::_AskWhere()
{
	if (fSavePanel == NULL) {
		BMessenger target(this);
		fSavePanel = new BFilePanel(B_SAVE_PANEL, &target, NULL, 0, false);
		BPath folder;
		if (r5_find_user_folder(R5_USER_PICTURES_FOLDER, &folder, true)
				== B_OK) {
			fSavePanel->SetPanelDirectory(folder.Path());
		}
		// The panels go away under any other kind of window.
		BWindow* const window = fSavePanel->Window();
		if (window->Lock()) {
			window->SetFeel(B_FLOATING_SUBSET_WINDOW_FEEL);
			window->AddToSubset(this);
			window->Unlock();
		}
	}
	fSavePanel->SetSaveText(BString(fName) << ".png");
	fSavePanel->Show();
}


// Undo, or do again
void
TowerWindow::_Step(bool back)
{
	if (fClosing)
		return;
	fTower->LockWorld();
	World& world = fTower->TheWorld();
	const bool could = back ? world.CanUndo() : world.CanRedo();
	BuildResult why;
	const bool done = back ? world.Undo(&why) : world.Redo(&why);
	fTower->UnlockWorld();
	_Sound(done ? kSoundBuild : kSoundNo);
	fHover = "";
	if (why != kBuilt)
		_SetLine(result_text(why));
	else if (back) {
		_SetLine(done ? B_TRANSLATE("Undone.")
			: could ? B_TRANSLATE("Too late to undo this.")
			: B_TRANSLATE("Nothing to undo."));
	} else {
		_SetLine(done ? B_TRANSLATE("Done again.")
			: could ? B_TRANSLATE("Too late to redo this.")
			: B_TRANSLATE("Nothing to redo."));
	}
	fHoverUntil = system_time() + kHoverTime;
	_Update();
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
		BAutolock lock(fPanels[kDockPanel]);
		fMood->SetValue(shows == kShowMood);
		fRent->SetValue(shows == kShowRent);
		fWait->SetValue(shows == kShowWait);
	}
	fTower->SetShows((Shows)shows);
	fHover = shows == kShowMood
		? B_TRANSLATE("Green: happy. Red: unhappy. Blue: needs cleaning.")
		: shows == kShowRent
			? B_TRANSLATE("Blue: low. Green: normal. Yellow: high. Red: very "
				"high.")
		: shows == kShowWait
			? B_TRANSLATE("Green: short wait. Red: long wait.")
			: "";
	_Update();
	if (fShowsMap && !fAtStart) {
		BAutolock lock(fPanels[kDockPanel]);
		fMap->Refresh();
	}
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
			case kMsgUndo:
			case kMsgRedo:
			case kMsgPhoto:
			case kMsgStatistics:
			case kMsgPeoplePage:
			case kMsgTasksPage:
				return;
		}
	}
	switch (message->what) {
		case kMsgState:
			if (!fClosing) {
				_WatchAway();
				_Update();
				_UpdateSound();
			}
			break;

		case kMsgNews:
			_TakeNews();
			break;

		case kMsgLooks:
			if (fShowsMap && !fAtStart && !fClosing) {
				BAutolock lock(fPanels[kDockPanel]);
				fMap->ShowLooks();
			}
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
				_Sound(kSoundPick);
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
			_ShowKeys(*message);
			break;

		case kMsgDoneSeen:
			_ShowPanel(kDonePanel, false);
			break;

		case kMsgFeastPhoto:
		case kMsgFeastGo:
			_SetFront(-1);
			if (message->what == kMsgFeastPhoto)
				_ShowPhoto();
			break;

		case kMsgGuideStop:
		case kMsgGuideSkip:
			fTower->LockWorld();
			fTower->TheWorld().SetGuide(message->what == kMsgGuideStop
				|| fGuideStep >= kGuideSteps ? 0 : fGuideStep + 1);
			fTower->UnlockWorld();
			_UpdateGuide();
			break;

		case kMsgBuilt:
		{
			const int32 result = message->GetInt32("result", kBuilt);
			if (result != kBuilt) {
				_Sound(kSoundNo);
				fHover = "";
				_SetLine(message->GetBool("removed", false)
					? BString(B_TRANSLATE("Can't demolish. Something else "
						"needs this."))
					: BString(result_text((BuildResult)result)));
				fHoverUntil = system_time() + kHoverTime;
				break;
			}
			_Sound(message->GetBool("removed", false) ? kSoundRemove
				: kSoundBuild);
			if (message->GetBool("moved", false))
				_EndMove();
			_Update();
			break;
		}

		case kMsgUndo:
		case kMsgRedo:
			_Step(message->what == kMsgUndo);
			break;

		case kMsgMoveRoom:
			_StartMove(message->GetInt32("room", -1));
			break;

		case kMsgCancelMove:
			_EndMove();
			break;

		case kMsgSells:
		{
			{
				BAutolock lock(fPanels[kCardsPanel]);
				fPalette->SetRented(fSells->Value() == 1);
				fHomesNote->SetText(fSells->Value() == 1
					? B_TRANSLATE("Rent comes in every season.")
					: B_TRANSLATE("You get the money at once."));
			}
			_PlacePanels();
			if (fTower->CurrentTool() == TowerView::kBuildRoom)
				_UseChosen();
			break;
		}

		case kMsgPhoto:
			_ShowPhoto();
			break;

		case kMsgPhotoClose:
			_ClosePhoto();
			break;

		case kMsgPhotoSave:
			_AskWhere();
			break;

		case B_SAVE_REQUESTED:
		{
			BAutolock lock(fPanels[kPhotoPanel]);
			fPhoto->Save(*message, BMessenger(this));
			break;
		}

		case kMsgPhotoSaved:
		{
			const status_t status = message->GetInt32("status", B_ERROR);
			if (status != B_OK) {
				_Warn(BString(B_TRANSLATE("The picture could not be saved."))
					<< " " << failure_text(status));
				break;
			}
			_ClosePhoto();
			fHover = "";
			_SetLine(B_TRANSLATE("The picture is saved."));
			fHoverUntil = system_time() + kHoverTime;
			break;
		}

		case kMsgCutOff:
			_AskCutOff(*message);
			break;

		case kMsgCutOffAnyway:
		{
			if (message->GetInt32("which", 0) != 1 || fClosing)
				break;
			const int32 lift = message->GetInt32("lift", -1);
			int32 floor;
			BuildResult result = kBuilt;
			fTower->LockWorld();
			World& world = fTower->TheWorld();
			if (message->FindInt32("floor", &floor) == B_OK)
				world.SetStop(lift, floor, false);
			else {
				result = world.StretchLift(lift,
					message->GetInt32("bottom", 0),
					message->GetInt32("top", 0));
			}
			fTower->UnlockWorld();
			BMessage built(kMsgBuilt);
			built.AddInt32("result", result);
			built.AddBool("removed", true);
			PostMessage(&built);
			break;
		}

		case kMsgChoose:
		{
			BAutolock lock(fPanels[kDockPanel]);
			fRemove->SetValue(B_CONTROL_OFF);
			lock.Unlock();
			fChosen = *message;
			_UseChosen();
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

		case kMsgStatistics:
			_ShowStatistics();
			break;

		case kMsgPeoplePage:
		case kMsgTasksPage:
			_ShowList(message->what);
			break;

		case kMsgShowTowerPage:
			_SetFront(-1);
			_ShowTowerPage();
			break;

		case kMsgStatsClose:
		case kMsgNewTowerClose:
		case kMsgSettingsClose:
			_SetFront(-1);
			break;

		case kMsgCreateTower:
			if (fFront == kNewPanel && _SaveOrAsk())
				_StartNew(*message);
			break;

		case kMsgPanelMoved:
		{
			void* panel = NULL;
			BPoint where;
			if (message->FindPointer("panel", &panel) != B_OK
				|| message->FindPoint("where", &where) != B_OK) {
				break;
			}
			for (int i = 0; i < kPanels; i++) {
				if (fPanels[i] == panel) {
					BAutolock lock(fPanels[i]);
					fPanels[i]->SetOffset(where - Frame().LeftTop());
				}
			}
			break;
		}

		case kMsgPanelDone:
			if (fFront != kStatsPanel && fFront != kNewPanel
				&& fFront != kSettingsPanel
				&& (fAtStart || fFront >= 0 || !fShows[kInfoPanel])) {
				Activate();
			}
			break;

		case kMsgPanelSized:
			_PlacePanels();
			break;

		case kMsgToolDone:
			// Esc: first the tool, then the cards, then the page
			if (fShows[kPhotoPanel])
				_ClosePhoto();
			else if (fMoving >= 0)
				_EndMove();
			else if (fTower->CurrentTool() != TowerView::kLook)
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
				_SetTool(TowerView::kRemove);
			} else
				_PutToolAway();
			break;

		case kMsgSpeed:
		{
			BAutolock lock(fPanels[kTopPanel]);
			const int32 step = std::max((int32)0,
				std::min(SpeedControl::kSpeeds - 1, fSpeeds->Value()));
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
			_SetShows(_IsOn(kDockPanel, fMood) ? kShowMood : kShowAll);
			break;

		case kMsgRentView:
			_SetShows(_IsOn(kDockPanel, fRent) ? kShowRent : kShowAll);
			break;

		case kMsgWaitView:
			_SetShows(_IsOn(kDockPanel, fWait) ? kShowWait : kShowAll);
			break;

		case kMsgZoomIn:
			fTower->ZoomBy(1.5f);
			break;

		case kMsgZoomOut:
			fTower->ZoomBy(1 / 1.5f);
			break;

		case kMsgMap:
			// Without room for it there is nothing to see of the choice.
			if (!fMapFits)
				break;
			_ShowMap(!fShowsMap);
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
			} else if (fTaskKind == kLiftTask) {
				if (message->what == kMsgTaskMain)
					done = world.RepairLift();
				else
					fLeftLift = world.BrokenLift();
			}
			fTower->UnlockWorld();
			if (!done) {
				_Sound(kSoundNo);
				_SetLine(result_text(kNoMoney));
				fHoverUntil = system_time() + kHoverTime;
			}
			_Update();
			break;
		}

		case kMsgSave:
		{
			if (fClosing)
				break;
			const status_t status = _Save();
			const status_t kept = status == B_OK ? _SaveSettings() : B_OK;
			if (status == B_OK && kept == B_OK)
				break;
			fHover = "";
			_SetLine(BString(status != B_OK
				? B_TRANSLATE("The tower could not be saved.")
				: B_TRANSLATE("The settings of TowerUp could not be saved."))
				<< " " << failure_text(status != B_OK ? status : kept));
			fHoverUntil = system_time() + 2 * kHoverTime;
			break;
		}

		case kMsgNew:
			_ShowNewTower();
			break;

		case kMsgOpen:
		{
			const BString name(message->GetString("name", ""));
			if ((fAtStart || name != fName) && _SaveOrAsk())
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

		case kMsgSettings:
			_ShowSettings();
			break;

		case kMsgPreferences:
			_UsePreferences();
			break;

		case kMsgFullScreen:
		{
			Preferences chosen = current_preferences();
			chosen.fullScreen = chosen.fullScreen == 0 ? 1 : 0;
			set_preferences(chosen);
			_UsePreferences();
			break;
		}

		case kMsgGoBack:
			_GoBack(message->GetString("path", ""));
			break;

		case kMsgAskRemove:
			_AskRemove(*message);
			break;

		case kMsgRemoveAnyway:
		{
			// The question goes, and nothing else takes the keyboard by itself.
			fRemoveAlert = BMessenger();
			if (!fClosing && _IsHere())
				_TakeKeys();
			if (message->GetInt32("which", 0) != 1 || fClosing || fAtStart)
				break;
			const int32 floor = message->GetInt32("floor", 0);
			const int32 cell = message->GetInt32("cell", 0);
			fTower->LockWorld();
			World& world = fTower->TheWorld();
			// It is still the one that was asked about.
			const Room* const room = world.RoomAt(floor, cell);
			const Lift* const lift = world.LiftAt(floor, cell);
			const bool same = (room != NULL ? room->id : -1)
					== message->GetInt32("room", -1)
				&& (lift != NULL ? lift->id : -1)
					== message->GetInt32("lift", -1);
			const bool gone = same && world.Remove(floor, cell);
			fTower->UnlockWorld();
			if (!same)
				break;
			BMessage built(kMsgBuilt);
			built.AddInt32("result", gone ? kBuilt : kInTheWay);
			built.AddBool("removed", true);
			PostMessage(&built);
			break;
		}

		case kMsgRenameTower:
			if (!fAtStart && !show_again(fNameWindow)) {
				NameWindow* const window = new NameWindow(this, fName);
				fNameWindow = BMessenger(window);
				window->Show();
			}
			break;

		case kMsgNewName:
		{
			const BString name(message->GetString("name", ""));
			// Another tower may have come meanwhile.
			if (fAtStart || name.IsEmpty() || name == fName
				|| fName != message->GetString("before", "")) {
				break;
			}
			const status_t status = rename_tower(fName, name);
			if (status == B_OK) {
				_Rename(name);
				PostMessage(kMsgSave);
			} else if (status == B_FILE_EXISTS)
				_Warn(failure_text(status));
			else {
				_Warn(BString(B_TRANSLATE("The tower could not be renamed."))
					<< " " << failure_text(status));
			}
			break;
		}

		case kMsgFolder:
		{
			BPath folder;
			entry_ref ref;
			// The folder opens anyway: it may show what is wrong.
			const status_t saved = _Save();
			if (saved != B_OK) {
				_Warn(BString(B_TRANSLATE("The tower could not be saved."))
					<< " " << failure_text(saved));
			}
			status_t status = towers_folder(folder);
			if (status == B_OK)
				status = get_ref_for_path(folder.Path(), &ref);
			if (status == B_OK)
				status = be_roster->Launch(&ref);
			if (status != B_OK && status != B_ALREADY_RUNNING) {
				_Warn(BString(B_TRANSLATE("The folder could not be opened."))
					<< " " << failure_text(status));
			}
			break;
		}

		case B_REFS_RECEIVED:
		{
			entry_ref ref;
			if (!fClosing && message->FindRef("refs", &ref) == B_OK) {
				Activate();
				_OpenFile(ref);
			}
			break;
		}

		case kMsgShowKeys:
			_ShowHelp(kKeysHelp);
			break;

		case kMsgHelp:
			_ShowHelp();
			break;

		case B_FONTS_UPDATED:
			BWindow::MessageReceived(message);
			_SetSizes();
			fKnowsCorners = false;
			_PlacePanels();
			break;

		case BAppearanceKit::B_THEME_CHANGED:
			fKnowsCorners = false;
			_PlacePanels();
			break;

		case B_COLORS_UPDATED:
		{
			BWindow::MessageReceived(message);
			fKnowsCorners = false;
			_PlacePanels();
			BAutolock lock(fPanels[kDockPanel]);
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
