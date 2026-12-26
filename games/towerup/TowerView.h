/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower on the screen: a thread lets the time go by and draws, with
 * Vulkan when there is a graphics card and with Canvas when there is not.
 */
#ifndef TOWER_VIEW_H
#define TOWER_VIEW_H


#include <Locker.h>
#include <Messenger.h>
#include <View.h>

#include <atomic>
#include <string>
#include <vector>

#include "Scene.h"


class BBitmap;
class VulkanPainter;


enum {
	kMsgPicked = 'pick',		// "room", "lift" or "person", or none
	kMsgBuilt = 'bilt',			// "result", "removed", "money"
	kMsgHover = 'hovr',			// "text": what it costs, or why not
	kMsgState = 'stat',			// a few times a second
	kMsgNews = 'news',			// "index" in TakeNews()
	kMsgToolDone = 'tdon',		// Escape
	kMsgPainterStopped = 'pstp'
};


class TowerView : public BView {
public:
	enum Tool {
		kLook = 0,
		kBuildRoom,
		kBuildLift,
		kRemove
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
			void				SetMinimized(bool minimized);
			// Not with a graphics card, even if there is one
			void				SetUseCard(bool use);
			// The card that draws, or an empty text
			BString				CardName();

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
			void				SetTool(Tool tool, int kind = 0);
			Tool				CurrentTool() const { return fTool; }
			int					ToolKind() const { return fToolKind; }
			void				SetShows(Shows shows);
			void				Pick(int room, int lift, int person);
			void				Follow(int person);
				// or -1
			int					Followed() const { return fFollowed; }

			View				Looks();
			void				LookAt(float cell, float floor);
				// the middle, smoothly
			void				Jump(const View& view);
			void				ZoomBy(float factor);
			BSize				PixelSize() const;

private:
								TowerView(const TowerView&);
			TowerView&			operator=(const TowerView&);

	static	int32				_Run(void* data);
			void				_Loop();
			bool				_PaintCard(VulkanPainter*& painter);
			bool				_PaintBitmap();
			void				_MoveView(float seconds);
			void				_MoveTitle(float seconds);
			void				_KeepInside(View& view) const;
			float				_LeastZoom() const;
			void				_ZoomAt(float factor, BPoint where);
			void				_Place(BPoint where);
			void				_Try();
			void				_Do();
			void				_ReleaseMouse(BPoint where);
			BPoint				_Pixels(BPoint where) const;
			void				_Tell(BMessage& message);

			World*				fWorld;
			BLocker				fLock;		// of all of this but the below
			Canvas				fCanvas;
			Shelf*				fShelf;
			Scene*				fScene;
			std::vector<News>	fNews;

			thread_id			fThread;
			std::atomic<bool>	fStop;
			std::atomic<bool>	fMinimized;
			std::atomic<bool>	fUseCard;
			std::atomic<bool>	fCardDraws;
			std::atomic<int>	fWidth;		// pixels
			std::atomic<int>	fHeight;
			std::atomic<int>	fSpeed;
			float				fScale;
			std::string			fCard;

			BLocker				fFrontLock;
			BBitmap*			fFront;		// what Draw() shows
			BBitmap*			fBack;
			std::atomic<bool>	fShown;		// the front is on the screen

			std::atomic<bool>	fTitle;
			float				fTitlePart;	// how much of it is there
			float				fTitleTime;	// seconds
			std::string			fDemo;		// its tower, saved

			View				fView;
			View				fGoal;
			bool				fGoes;		// to the goal
			BPoint				fZoomPoint;	// pixels that stay in place
			bool				fZooms;
			float				fDriftX;	// pixels a second, after a drag
			float				fDriftY;

			Tool				fTool;
			int					fToolKind;
			Hand				fHand;
			int					fFollowed;
			bool				fPressed;
			bool				fPans;
			bool				fMoved;
			BPoint				fPressPoint;	// pixels
			BPoint				fLastPoint;
			bigtime_t			fLastMove;
			int					fPressFloor;
			int					fPressCell;
			int					fStretches;		// a lift, or -1
};


#endif	// TOWER_VIEW_H
