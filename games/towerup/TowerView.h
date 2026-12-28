/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower on the screen: a thread lets the time go by and draws, with
 * Vulkan when there is a graphics card and with Canvas when there is not.
 */
#ifndef TOWER_VIEW_H
#define TOWER_VIEW_H


#include <Message.h>
#include <Locker.h>
#include <Messenger.h>
#include <View.h>

#include <atomic>
#include <string>
#include <vector>

#include "Preferences.h"
#include "Chase.h"
#include "Scene.h"


class BBitmap;
class VulkanPainter;


enum {
	kMsgPicked = 'pick',		// "room", "lift" or "person", or none
	kMsgBuilt = 'bilt',			// "result", "removed", "money", "moved"
	kMsgAskRemove = 'askr',			// "floor", "cell", "room", "lift"
	kMsgCutOff = 'cuto',			// it would cut off "rooms": "lift" with
								// "bottom" and "top", or without "floor"
	kMsgHover = 'hovr',			// "text": what it costs, or why not; from the
								// keys also "name", "line", "enter" and
								// "sideways", "upward"
	kMsgState = 'stat',			// a few times a second
	kMsgNews = 'news',			// "index" in TakeNews()
	kMsgToolDone = 'tdon',		// Escape
	kMsgLooks = 'look',			// the view went somewhere else
	kMsgPainterStopped = 'pstp'
};


class TowerView : public BView {
public:
	enum Tool {
		kLook = 0,
		kBuildRoom,
		kBuildLift,
		kRemove,
		kMoveRoom		// the kind is the number of the room
	};

								// The messages go to the window.
								TowerView();
	virtual						~TowerView();

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);
	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();

			// The window is shown.
			void				Start();
			// Afterwards kMsgPainterStopped comes; then Join().
			void				Stop();
			void				Join();
			bool				IsRunning() const { return fThread >= 0; }
			// Minimized, or on another workspace: the time goes on, and
			// nothing is drawn.
			void				SetHidden(bool hidden);
			// Not with a graphics card, even if there is one
			void				SetUseCard(bool use);
			// The card that draws, or an empty text
			BString				CardName();
			// A card drew before, also when it has stopped since.
			bool				HadCard() const { return fHadCard; }

			// Lock the world before using it, and only for a moment.
			bool				LockWorld() { return fLock.Lock(); }
			void				UnlockWorld() { fLock.Unlock(); }
			World&				TheWorld() { World& world = *fWorld;
									return world; }
			// Another tower; the view owns it.
			void				SetWorld(World* world);
			std::vector<News>	TakeNews();
			Shelf*				Pictures() { return fShelf; }
				// NULL until they are read

			// The start screen, over a tower of its own; the time goes on.
			// Without it: SetWorld() first.
			void				SetTitle(bool shows);

			void				SetSpeed(int speed);
				// 0: the time stands still
			int					Speed() const { return fSpeed; }
			// `look` of a room, or -1; `rented`: a home that is let
			void				SetTool(Tool tool, int kind = 0, int look = -1,
									bool rented = false);
			Tool				CurrentTool() const { return fTool; }
			// The arrows and Enter build, from here on.
			void				StartKeys();
			// Black and yellow lines round what is built
			void				SetContrast(bool on);
			// How it moves and what it shows
			void				SetPreferences(const Preferences& chosen);
			// The person works in another window.
			void				SetAway(bool away) { fAway = away; }
			// What the explanation is about, and the point of its panel:
			// where, in this view, and how high, below 0 when it points up
			void				SetSpot(const GuideSpot& spot);
			void				SetTip(BPoint where, float height,
									rgb_color color);
			int					ToolKind() const { return fToolKind; }
			void				SetShows(Shows shows);
			// While the world is locked
			Shows				CurrentShows() const { return fHand.shows; }
			void				Pick(int room, int lift, int person);
			void				Follow(int person);
			// False when he or she is outside
			bool				PlaceOf(int person, float& x,
									float& floor);
				// or -1
			int					Followed() const { return fFollowed; }

			View				Looks();
			void				LookAt(float cell, float floor);
				// the middle, smoothly
			// The zoom is in pixels for a meter; the same tower is as large
			// at every scale with this one more.
			float				Scale() const { return fScale; }
			void				Jump(const View& view);
			void				ZoomBy(float factor);
			BSize				PixelSize() const;

private:
								TowerView(const TowerView&);
			TowerView&			operator=(const TowerView&);

	static	int32				_Run(void* data);
			void				_Loop();
			void				_Wake();
			void				_SizeChanged();
			void				_MakeSigns(float scale);
			void				_TellLooks(bigtime_t now);
			bool				_PaintCard(VulkanPainter*& painter);
			bool				_PaintBitmap();
			void				_MoveAtEdge(float seconds);
			void				_MoveView(float seconds);
			void				_MoveTitle(float seconds);
			void				_KeepInside(View& view) const;
			float				_LeastZoom() const;
			void				_ZoomAt(float factor, BPoint where);
			void				_Press(BPoint where);
			void				_Release(BPoint where);
			bool				_TakeToolKey(int8 key);
			int					_KeyCells() const;
			void				_PlaceKeys();
			void				_StopKeys();
			void				_AddKeys(BMessage& message, BuildResult result,
									int64_t cost);
			void				_Place(BPoint where);
			void				_Try();
			void				_Do();
			void				_ReleaseMouse(BPoint where);
			BPoint				_Pixels(BPoint where) const;
			void				_Tell(BMessage& message);

			World*				fWorld;
			BLocker				fLock;		// of all of this but the below
			Canvas				fCanvas;
			std::atomic<Shelf*>	fShelf;
			Scene*				fScene;
			std::vector<News>	fNews;

			thread_id			fThread;
			std::atomic<bool>	fStop;
			std::atomic<bool>	fHidden;
			sem_id				fWakes;		// a tower that stands still waits
			std::atomic<bool>	fUseCard;
			std::atomic<bool>	fTriesCard;
			std::atomic<bool>	fHadCard;
			std::atomic<bool>	fCardDraws;
			std::atomic<int>	fResized;	// goes up with every change
			std::atomic<int>	fWidth;		// pixels
			std::atomic<int>	fHeight;
			std::atomic<int>	fSpeed;
			std::atomic<float>	fScale;
			std::string			fCard;

			BLocker				fFrontLock;
			BBitmap*			fFront;		// what Draw() shows
			BBitmap*			fBack;
			std::atomic<bool>	fShown;		// the front is on the screen

			std::atomic<bool>	fAway;
			std::atomic<int>	fImages;	// a second, at most
			bool				fCalm;
			bool				fEdges;
			float				fEdgeSpeed;	// pixels a second
			bool				fToldEdge;	// for TOWERUP_PANELS
			bool				fZoomsAtMouse;
			bool				fPullsBack;
			bool				fAsksFirst;
			bool				fInside;	// the pointer is in this view

			std::atomic<bool>	fTitle;
			float				fTitlePart;	// how much of it is there
			float				fTitleTime;	// seconds
			std::string			fDemo;		// its tower, saved

			std::vector<Item>	fDrawnStill;	// the last image
			std::vector<Item>	fDrawnMoving;
			bool				fDrawn;		// there is one that is right
			View				fToldLooks;	// with kMsgLooks
			bigtime_t			fToldTime;

			View				fView;
			View				fGoal;
			bool				fGoes;		// to the goal
			BPoint				fZoomPoint;	// pixels that stay in place
			bool				fZooms;
			float				fDriftX;	// pixels a second, after a drag
			float				fDriftY;

			Tool				fTool;
			int					fToolKind;
			int					fToolLook;
			bool				fToolRented;
			Hand				fHand;
			bool				fKeys;		// the hand goes with the arrows
			int					fKeyX;
			int					fKeyFloor;
			BPoint				fMouse;		// where it was lately
			BPoint				fEdgeMouse;	// also where a small move went
			int					fFollowed;
			Chase				fChase;
			bool				fPressed;
			BMessage			fAsks;		// when the button goes up
			bool				fPans;
			bool				fMoved;
			BPoint				fPressPoint;	// pixels
			BPoint				fLastPoint;
			bigtime_t			fLastMove;
			int					fPressFloor;
			int					fPressCell;
			int					fStretches;		// a lift, or -1
			int					fPulls;			// its top (1) or its bottom (-1)
};


#endif	// TOWER_VIEW_H
