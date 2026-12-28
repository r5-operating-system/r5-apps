/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The column at the right: how the tower does, or what was clicked.
 */
#ifndef INFO_PANEL_H
#define INFO_PANEL_H


#include <GroupView.h>
#include <String.h>

#include <initializer_list>
#include <vector>

#include "World.h"


class BButton;
class BStringView;
class BTextView;
class BarView;
class DaysView;
class FirstView;
class BitmapView;
class FloorGrid;
class PersonRow;
class GlassLabel;
class PlanView;
class ChoiceRow;
class StyleTile;
class SwitchRow;
class TaskCard;
class TowerView;
class PanelChoice;

namespace BAppearanceKit {
	class BTextField;
	class BToolButton;
}


enum {
	kMsgCloseInfo = 'clin',
	kMsgUndo = 'undo',
	kMsgMoveRoom = 'mvrm',		// "room": the player chooses where
	kMsgShow = 'show',			// "room", "lift" or "person": go there;
								// with "follow" it stays with the person
	kMsgStatistics = 'sttc',
	kMsgShowTowerPage = 'stwr',
	kMsgPeoplePage = 'pepl',
	kMsgTasksPage = 'tsks'
};


class InfoPanel : public BGroupView {
public:
			// The name of what it shows goes in the tab of its window.
								InfoPanel(TowerView* tower);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

			// The same page, made again
			void				ShowAgain();
			void				SetBarRoom(float room);
			float				BarRoom() const { return fBarRoom; }

			void				ShowTower();
			void				ShowRoom(int id);
			void				ShowLift(int id);
			void				ShowPerson(int id);
			// One who comes back, also while not here
			void				ShowKnown(int guest);
			// Everyone, with a field to search in
			void				ShowPeople();
			void				ShowTasks();
			void				ShowPet(int id);
			// What the builders can do in this room
			void				ShowRemodel(int room);
			// Whether there was someone to open on the page with people
			bool				OpenChosen(bool first);
			void				SetTowerName(const BString& name);
			// For high contrast: the same page with other colors
			bool				ShowsTower() const { return fWhat == kTower; }
			// Once the page has its size: the name that was given stays in
			// view, also when the page got longer above it.
			void				ShowName();
			// The numbers of now; kMsgCloseInfo when it is gone.
			void				Refresh();
			// Writes which pages are wider than the panel
			void				CheckPages();

private:
	enum What {
		kNothing = 0,
		kTower,
		kRoom,
		kLiftShaft,
		kPerson,
		kKnown,
		kPeoplePage,
		kTasksPage,
		kPetPage,
		kRemodelPage
	};
	// Someone in the list of people
	struct Entry {
		int				group;
		int				person;		// or -1
		int				known;		// a KnownGuest, or -1
		int				look;
		BString			name;
		BString			note;
	};
	struct Line {
		GlassLabel*		value;
		int				which;
	};

			void				_SetSizes();
			float				_CheckWidth(const char* page);
			void				_Begin(What what, int id);
			void				_End();
			void				_SetTitle(const char* title);
			void				_AddTitle(const char* title);
			void				_AddNote(const char* text);
			void				_AddLine(int which, const char* label);
			// This season and the last one beside each other
			void				_AddMoneyLine(int which, const char* label);
			void				_SetLine(int which, const char* text);
			BarView*			_AddBar();
			void				_SetBar(BarView* bar, float value,
									bool mood);
			// How much of what there is is used; red when it is too much
			void				_SetLoad(float load);
			BButton*			_AddButton(const char* label, uint32 what,
									bool accent = false);
			BButton*			_MakeButton(const char* label, uint32 what,
									bool accent);
			// Two of the same width beside each other
			BGroupView*			_MakePair(BButton* first, BButton* second);
			void				_AddPicture();
			void				_ShowPicture();
			void				_AddName(const BString& name);
			void				_ShowRiders(int car);
			void				_AddPeople(const std::vector<int>& people);
			void				_AddPatients(const Room& room);
			// Of two or more, each as wide as the others
			PanelChoice*		_AddChoice(
									std::initializer_list<const char*> names,
									uint32 what, int value);

			void				_BuildTower(const World& world);
			void				_BuildRoom(const World& world,
									const Room& room);
			void				_BuildFind(const Room& room);
			void				_BuildRemodel(const World& world,
									const Room& room);
			void				_RefreshRemodel(const World& world,
									const Room& room);
			void				_ShowStyles(const Room& room);
			void				_BuildPet(const World& world,
									const Pet& pet);
			void				_RefreshPet(const World& world,
									const Pet& pet);
			void				_BuildStation();
			void				_BuildReviews(const Room& room);
			void				_BuildCharacter(const World& world);
			void				_BuildKnown(const World& world,
									KnownGuest guest);
			void				_BuildPeople();
			void				_BuildTasks(const World& world);
			void				_RefreshKnown(const World& world);
			// Again when the names are others, or `always`
			void				_RefreshPeople(const World& world,
									bool always = false);
			void				_RefreshTasks(const World& world);
			void				_ShowPortraits();
			void				_ChoosePerson(const BMessage& message);
	static	uint32				_TasksMark(const World& world);
			void				_BuildVisitors(const World& world,
									const Room& room);
			void				_BuildLift(const Lift& lift);
			void				_BuildCondition(const Lift& lift);
			void				_BuildPerson(const World& world,
									const Person& person);
			void				_SetName(const BString& text);
			void				_RefreshTower(const World& world);
			void				_RefreshButtons(const World& world,
									const Room& room);
			void				_ShowFollowed(bool followed);
			void				_RefreshRoom(const World& world,
									const Room& room);
			void				_RefreshStation();
			void				_RefreshFlow(const World& world,
									const Room& room);
	static	int					_CountOf(const World& world,
									const Room& room);
			void				_RefreshLift(const Lift& lift);
			void				_RefreshPerson(const World& world,
									const Person& person);
			uint32				_Mark(const World& world) const;
	static	uint32				_Mark(const Lift& lift);

			TowerView*			fTower;
			float				fBarRoom;
			BString				fTowerName;
			What				fWhat;
			int					fId;
			uint32				fMark;		// builds again when it changes
			uint32				fLiftMark;
			int					fFocus;		// what had the keyboard, or -1
			int					fCounted;	// people and state of the room
			std::vector<Line>	fLines;
			BarView*			fBar;
			BitmapView*			fPicture;
			bool				fSharp;		// the large one is there
			int					fPictureMark; // of the shelf, or -1
			BButton*			fRemodel;	// to that page
			std::vector<ChoiceRow*> fWorks;	// in the order of the values
			std::vector<WorkKind> fWorkKinds;
			std::vector<StyleTile*> fStyles;
			std::vector<bool>	fSharpStyles;
			SwitchRow*			fAll;		// all rooms like this one
			WorkKind			fWork;		// that is chosen
			int					fNewLook;
			bool				fEverywhere;
			BButton*			fStart;
			BButton*			fOpen;		// what was found
			BButton*			fRent;
			BButton*			fMove;		// to another place
			BButton*			fPlay;		// a new one
			PanelChoice*		fProgram;
			DaysView*			fCustomers;
			PanelChoice*		fDays;
			BButton*			fFollow;
			BButton*			fFollowing;	// in its place
			BAppearanceKit::BTextField* fName;
			bool				fShowsName;	// scroll to it
			bool				fTyping;	// a name, not given yet
			BString				fTyped;
			int32				fSelected[2];	// in it
			PlanView*			fPlan;
			FirstView*			fFirst;
			BButton*			fLonger;	// platform
			BButton*			fSecond;	// track
			BStringView*		fNote;		// why not, or that it is full
			std::vector<BAppearanceKit::BToolButton*> fRiders;
									// who is in each car
			FloorGrid*			fFloors;

			bool				fAllReviews;
			BGroupView*			fCharacters;	// their cards
			int					fCharacter;		// that is chosen there
			BButton*			fChoose;
			BAppearanceKit::BTextField* fSearch;
			BGroupView*			fList;
			std::vector<Entry>	fEntries;
			std::vector<PersonRow*> fRows;	// one for each entry
			std::vector<bool>	fSharpRows;
			int					fChosen;	// person, or -1
			int					fChosenGuest;	// or -1
			BButton*			fShow;
			BButton*			fFollowButton;
			BStringView*		fMore;		// how many more there are
			std::vector<TaskCard*> fTasks;
			int					fTask;		// that is chosen, or -1
			BButton*			fSwap;
};


#endif	// INFO_PANEL_H
