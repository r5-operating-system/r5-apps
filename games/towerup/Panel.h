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

#include <deque>
#include <vector>

#include <SegmentedControl.h>
#include <ToolButton.h>


class BGroupLayout;
class PanelView;


// For text that says less than the rest. The glass gets darker when there is
// something dark behind it, so in a light theme this may not be too light.
rgb_color				quiet_text_color();


// For people who need more contrast: black panels with a white line, white
// text, and yellow for what is chosen. These follow it, and the theme when it
// is off.
void					set_high_contrast(bool on);
bool					has_high_contrast();
rgb_color				panel_text_color();
rgb_color				panel_accent_color();
// Behind a card in a panel; the panel shows through.
rgb_color				card_face_color();
rgb_color				card_line_color();
// Better and worse, as text or a bar on a panel
rgb_color				good_color();
rgb_color				bad_color();
rgb_color				star_color();
// Glass, or black: for what is in a panel, also what comes later
void					dress_views(BView* root);
// A card: its face and the line round it
void					draw_card(BView* view, BRect frame);


// What a text says with its color; high contrast has its own.
enum Ink {
	kPlainInk = 0,
	kQuietInk,
	kGoodInk,
	kBadInk,
	kStarInk
};


// Text on glass, over the blur
class GlassLabel : public BStringView {
public:
								GlassLabel(const char* text,
									bool quiet = false);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

			// After other colors
			void				Refresh() { _SetColor(); }
			void				SetInk(Ink ink);

private:
			void				_SetColor();

			Ink					fInk;
};


// A button with a glyph or a word that can also be seen with high contrast
class PanelToolButton : public BAppearanceKit::BToolButton {
public:
								PanelToolButton(const char* name,
									int32 glyph, BMessage* message);
								PanelToolButton(const char* name,
									const char* label, BMessage* message);

	virtual	void				Draw(BRect updateRect);
};


// Of two or more, at least this wide. BSegmentedControl does not look at the
// explicit sizes, and then a layout cuts it off.
class PanelChoice : public BAppearanceKit::BSegmentedControl {
public:
								PanelChoice(const char* name,
									BMessage* message);

			void				SetLeast(float width);

	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();
	virtual	BSize				MaxSize();

private:
			float				fLeast;
};


// The ring of what the keyboard is at
void					draw_ring(BView* view, BRect frame, float radius);
void					draw_ring(BView* view, BRect frame, float radius,
							rgb_color color);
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
	kMsgPanelDone = 'pndn',		// it needs the keyboard no longer
	kMsgPanelMoved = 'pnmv'		// "panel", "where": by the player
};


// The size that a view would like to have. BLayout::PreferredSize() does not
// tell: with more than one view in a group it is the sum of their smallest
// sizes (SimpleLayouter::AddConstraints()).
BSize							wanted_size(BView* view);


class Panel : public BWindow {
public:
			// Round ends in every theme, or the corners of a card. Only one
			// with `keys` takes the keyboard, and only for its text fields.
			// One that has a message to `close` it is a window with the tab
			// of the theme, that the player can move.
								Panel(BWindow* over, const char* name,
									orientation direction, float spacing,
									bool round, bool keys = false,
									uint32 close = 0);

			BGroupLayout*		Content();
			// Between its views and round them, with a font of 12
			void				SetSizes(float spacing, float x, float y);
			// The first control in it that takes keys has them now. Esc
			// gives them back.
			void				TakeKeyboard();
			// A press on the panel itself tells the game's window this.
			// With a view only a press on it, or on something in it, counts.
			void				SetPressMessage(uint32 what,
									BView* where = NULL);
			// The size it wants, at most this; the panel is locked.
			BSize				WantedSize(BSize most);
			// For a check in the system itself: writes the sizes of each
			// panel when TOWERUP_PANELS is in the environment.
			void				Report(BSize most, const char* more = "");
			// High contrast went on or off.
			void				Dress();
			// Measures everything in it anew. A view that is measured
			// itself, a BScrollView for one, does not always tell the
			// layouts around it about its new size.
			void				Renew();
			// Enter in a text field also goes to the tower, as without one.
			void				SetEnterGoesOn() { fEnterGoesOn = true; }
			// Against the edge of the window: square in every theme
			void				SetFlat() { fFlat = true; }
			// For a flat one along the bottom of a window with round corners
			void				SetLowerCorners(float left, float right);
			// Only a tab of the theme, to stand on another panel. A click
			// on it sends `what`. False if this R5 cannot do that.
			bool				BecomeTab(const char* title, uint32 what);
			// How wide its border is, which does not show either
			float				Border() const;
			bool				IsTab() const { return fIsTab; }
			// For one that belongs to the panel it stands on
			void				SetNoShadow();
			// A click does not bring it before the others.
			void				SetStaysBehind();
			// The corners belong to the theme and the size.
			void				Place(BPoint where, BSize size);
			// How much the tab and the border add at the top
			float				TabHeight();
			// The player moved it: where it is now, from the game's window
			bool				IsMoved(BPoint& offset) const;
			void				SetOffset(BPoint offset);
			// It goes back to its own place the next time.
			void				ForgetPlace();
			// The game's window ends it.
			void				End();

	virtual	void				Show();
	virtual	void				FrameMoved(BPoint where);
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
			bool				fFlat = false;
			bool				fIsTab = false;
			bool				fEnterGoesOn = false;
			bool				fKeys;
			bool				fGlass;
			uint32				fPress;
			BView*				fPressPlace = NULL;
			uint32				fClose;
			std::deque<BPoint>	fPlaces;	// where it was put lately
			bool				fMoved;		// by the player
			BPoint				fOffset;
			BString				fName;
			bool				fMayEnd;
			float				fRadius;
			float				fLeftCorner = 0;	// below
			float				fRightCorner = 0;
			BString				fReported;
};


#endif	// PANEL_H
