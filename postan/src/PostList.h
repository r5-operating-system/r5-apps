/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The list of posts, notifications and people: rows of any height, with
 * text, links, pictures and buttons in them. It knows nothing of the server;
 * its window hears what the person pressed.
 */
#ifndef POST_LIST_H
#define POST_LIST_H


#include <View.h>

#include <memory>
#include <vector>

#include "Icons.h"
#include "Model.h"
#include "Pictures.h"
#include "TextBlock.h"


class BButton;
class BarberPole;

namespace BAppearanceKit {
	class BSegmentedControl;
}


enum row_kind {
	ROW_POST,
	ROW_LINE,
		// a person or a post in two lines: a notification, a message
	ROW_TAG,
	ROW_HEADING,
	ROW_PROFILE
};


struct Row {
	row_kind			kind = ROW_POST;
	BString				id;
		// the same after the list is loaded again

	// ROW_POST
	PostRef				post;
	bool				chosen = false;
		// the post that the side is about: larger, with its date
	bool				thread = false;
		// the row under it answers it
	bool				showText = false;
	bool				showMedia = false;
	std::vector<bool>	votes;
	bool				showResults = false;
	PostText			translation;
	BString				translatedBy;
	bool				translated = false;

	// ROW_LINE, and the title of ROW_TAG and ROW_HEADING
	PersonRef			person;
	BString				title;
	BString				detail;
	time_t				when = 0;
	icon_id				icon = ICON_NONE;
	bool				unread = false;
	Notification		notification;
	BString				conversation;

	// ROW_PROFILE
	Relation			relation;
	bool				own = false;
	int32				tab = 0;
};

typedef std::shared_ptr<Row> RowRef;


enum spot_kind {
	SPOT_NONE,
	SPOT_PERSON,
	SPOT_BOOSTER,
	SPOT_LINK,
	SPOT_ABOUT_LINK,
	SPOT_FIELD_LINK,
		// "index" is the field, "part" the link in it
	SPOT_MEDIA,
	SPOT_REPLY,
	SPOT_BOOST,
	SPOT_LIKE,
	SPOT_SAVE,
	SPOT_MORE,
	SPOT_SHOW_TEXT,
	SPOT_SHOW_MEDIA,
	SPOT_CHOICE,
	SPOT_VOTE,
	SPOT_RESULTS,
	SPOT_QUOTE,
	SPOT_ORIGINAL
};


struct Spot {
	spot_kind			kind = SPOT_NONE;
	int32				index = 0;
	int32				part = 0;
	BRect				frame;
		// from the left top of the row
};


class PostList;


// What the window does. "row" stays valid for the call.
class PostListListener {
public:
	virtual						~PostListListener() {}

	virtual	void				RowOpened(PostList* list, RowRef row) = 0;
	virtual	void				SpotPressed(PostList* list, RowRef row,
									const Spot& spot, BPoint screen) = 0;
	virtual	void				MenuAsked(PostList* list, RowRef row,
									BPoint screen) = 0;
	virtual	void				ProfileButton(PostList* list, RowRef row,
									bool follow) = 0;
	virtual	void				ProfileTab(PostList* list, RowRef row,
									int32 tab) = 0;
	virtual	void				EndReached(PostList* list) = 0;
	virtual	void				EmptyButton(PostList* list) = 0;
	virtual	void				SelectionChanged(PostList* list) = 0;
};


class PostList : public BView {
public:
								PostList(const char* name,
									PostListListener* listener);
	virtual						~PostList();

	// The place of what is in view stays, by the id of its row.
			void				SetRows(const std::vector<RowRef>& rows,
									const BString& server);
			const std::vector<RowRef>& Rows() const { return fRows; }
			void				RowChanged(const RowRef& row);
			void				PostsChanged();
				// what is in them, not which there are
	// Under the last row, or in the middle when there is none.
			void				SetState(bool loading, const char* text,
									const char* button = NULL);

			RowRef				Selection() const;
			void				Select(const RowRef& row, bool show = true);
			void				ScrollToRow(const RowRef& row);
			void				ScrollToTop();
			bool				IsAtTop() const;

	virtual	void				AttachedToWindow();
	virtual	void				DetachedFromWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* drag);
	virtual	void				MouseUp(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 count);
	virtual	void				MakeFocus(bool focus = true);
	virtual	void				WindowActivated(bool active);
	virtual	void				ScrollTo(BPoint where);
	virtual	bool				GetToolTipAt(BPoint where, BToolTip** _tip);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			struct Layout;
			struct Colors;

			void				_LayoutAll();
			void				_LayoutRow(size_t index);
			void				_LayoutPost(const Row& row, Layout& layout);
			void				_LayoutLine(const Row& row, Layout& layout);
			void				_LayoutProfile(const Row& row,
									Layout& layout);
			float				_LayoutPoll(const Row& row, Layout& layout,
									float left, float top, float width);
			void				_Place();
				// the rows under each other, and the scroll bar
			void				_PlaceControls();
			void				_DrawPost(const Row& row,
									const Layout& layout, float top,
									const Colors& colors);
			void				_DrawActions(const Row& row,
									const Layout& layout, float top,
									const Colors& colors);
			void				_DrawMedia(const Row& row,
									const Layout& layout, float top,
									const Colors& colors);
			void				_DrawPoll(const Row& row,
									const Layout& layout, float top,
									const Colors& colors);
			void				_DrawLine(const Row& row,
									const Layout& layout, float top,
									const Colors& colors);
			void				_DrawProfile(const Row& row,
									const Layout& layout, float top,
									const Colors& colors);
			void				_DrawPerson(const PersonRef& person,
									BRect circle, const Colors& colors);
			void				_DrawState(const Colors& colors);
			void				_DrawButton(BRect frame, const char* label,
									bool pressed, bool enabled = true);
			void				_Text(const char* text, BPoint baseline,
									float width, const BFont& font,
									rgb_color color);
			int32				_RowAt(float y) const;
			Spot				_SpotAt(BPoint where, int32* _row) const;
			bool				_IsPressed(const Layout& layout,
									const Spot& spot) const;
			void				_InvalidateRow(int32 index);
			void				_MoveSelection(int32 by);
			void				_Fonts();

			PostListListener*	fListener;
			std::vector<RowRef>	fRows;
			std::vector<std::unique_ptr<Layout>> fLayouts;
			BString				fServer;
			Pictures			fPictures;
			BString				fSelected;
				// the id of the row
			int32				fPressedRow;
			Spot				fPressed;
			bool				fInside;
			float				fWidth;
			float				fTotal;
			bool				fLoading;
			BString				fStateText;
			BarberPole*			fPole;
			BButton*			fEmptyButton;
			BFont				fPlain;
			BFont				fBold;
			BFont				fSmall;
			BFont				fSmallBold;
			BFont				fLarge;
			BFont				fTitle;
			BButton*			fMessageButton;
			BButton*			fFollowButton;
			BAppearanceKit::BSegmentedControl* fTabs;
};


#endif	// POST_LIST_H
