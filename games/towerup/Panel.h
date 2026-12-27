/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A sheet of glass that floats over the tower. It is a window of its own, so
 * that the compositor can blur what the tower's window draws behind it;
 * without a graphics card it is a plain panel. The window of the game says
 * where it lies.
 */
#ifndef PANEL_H
#define PANEL_H


#include <GroupView.h>
#include <Messenger.h>
#include <StringView.h>
#include <Window.h>

#include <vector>


class BGroupLayout;
class PanelView;


// For text that says less than the rest. The glass gets darker when there is
// something dark behind it, so in a light theme this may not be too light.
rgb_color				quiet_text_color();


// Text on glass, over the blur
class GlassLabel : public BStringView {
public:
								GlassLabel(const char* text,
									bool quiet = false);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_SetColor();

			bool				fQuiet;
};


// The ring of what the keyboard is at
void					draw_ring(BView* view, BRect frame, float radius);
// What Tab goes to in `view` and below it
void					find_navigable(BView* view, std::vector<BView*>& found);
// Scrolls what `view` is in until it can be seen
void					scroll_into_view(BView* view);


// Buttons or cards in a panel that never has the keyboard: the game's window
// gets the keys, and says which one has the ring.
class MarkGroup : public BGroupView {
public:
								MarkGroup(orientation direction,
									float spacing);

			void				SetMarked(BView* child);
			BView*				Marked() const { return fMarked; }

	virtual	void				DrawAfterChildren(BRect updateRect);

private:
			BView*				fMarked;
};


enum {
	kMsgPanelSized = 'pnsz',	// what is in it has another size
	kMsgPanelDone = 'pndn'		// it needs the keyboard no longer
};


// The size that a view would like to have. BLayout::PreferredSize() does not
// tell: with more than one view in a group it is the sum of their smallest
// sizes (SimpleLayouter::AddConstraints()).
BSize							wanted_size(BView* view);


class Panel : public BWindow {
public:
			// Round ends in every theme, or the corners of a card. Only one
			// with `keys` takes the keyboard, and only for its text fields.
								Panel(BWindow* over, const char* name,
									orientation direction, float spacing,
									bool round, bool keys = false);

			BGroupLayout*		Content();
			// Between its views and round them, with a font of 12
			void				SetSizes(float spacing, float x, float y);
			// The first control in it that takes keys has them now. Esc
			// gives them back.
			void				TakeKeyboard();
			// A press on the panel itself tells the game's window this.
			void				SetPressMessage(uint32 what);
			// The size it wants, at most this; the panel is locked.
			BSize				WantedSize(BSize most);
			// For a check in the system itself: writes the sizes of each
			// panel when TOWERUP_PANELS is in the environment.
			void				Report(BSize most, const char* more = "");
			// The corners belong to the theme and the size.
			void				Place(BPoint where, BSize size);
			// The game's window ends it.
			void				End();

	virtual	void				Show();
	virtual	void				WindowActivated(bool active);
	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			bool				_Writes() const;

			BMessenger			fOver;
			PanelView*			fView;
			bool				fRound;
			bool				fKeys;
			bool				fGlass;
			uint32				fPress;
			bool				fMayEnd;
			float				fRadius;
			BString				fReported;
};


#endif	// PANEL_H
