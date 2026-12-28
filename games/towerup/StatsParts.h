/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the statistics are made of: tiles with one figure, charts of the
 * seasons, and tables.
 */
#ifndef STATS_PARTS_H
#define STATS_PARTS_H


#include <Control.h>
#include <GroupView.h>
#include <String.h>

#include <map>
#include <memory>
#include <vector>

#include "IconButton.h"
#include "World.h"


class BBitmap;
class BButton;
class BStringView;


// How something is said: better, worse, or neither
enum Tone {
	kPlainTone = 0,
	kGoodTone,
	kBadTone
};


// Icons at the scale of the screen
class IconShelf {
public:
								IconShelf(float side);
								~IconShelf();

			// The view is that of a window; its left top corner goes to
			// `where`.
			void				Draw(BView* view, IconName icon,
									BPoint where);
			float				Side() const;

private:
			float				fGivenSide;	// with a font of 12
			float				fScale;
			float				fMade;		// pixels
			std::map<int, std::unique_ptr<BBitmap>> fIcons;
};


// One figure, what it is, and how it changed
class Tile : public BView {
public:
								Tile();

			void				Set(IconName icon, const BString& name,
									const BString& value,
									const BString& note = "",
									Tone tone = kPlainTone);

	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			IconName			fIcon;
			BString				fTitle;
			BString				fValue;
			BString				fNote;
			Tone				fTone;
			IconShelf			fIcons;
};


// One value for each season, as a line or as bars. The one under the pointer
// is written out.
class Chart : public BView {
public:
								Chart(const char* title, bool bars);

	enum Unit {
		kCount = 0,
		kThousands,		// of money
		kPercent,
		kMinutes
	};
			void				SetUnit(Unit unit) { fUnit = unit; }
			// The first one is of season `first`, counted from the start.
			void				Set(const std::vector<double>& values,
									int first, const World& world);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			BString				_Text(double value) const;
			BRect				_Plot() const;
			float				_X(size_t at) const;

			BString				fTitle;
			bool				fBars;
			Unit				fUnit;
			std::vector<double>	fValues;
			int					fFirst;
			Season				fSeasons[4];	// of each quarter here
			int					fAt;		// under the pointer, or -1
};


// Where the money comes from and goes: a bar for each, now and last season
class BarTable : public BView {
public:
	struct Row {
		IconName		icon;
		BString			name;
		int64			now;
		int64			last;

		bool operator==(const Row& other) const
			{ return icon == other.icon && name == other.name
				&& now == other.now && last == other.last; }
	};

								BarTable();

			void				Set(const std::vector<Row>& rows);

	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			std::vector<Row>	fRows;
			IconShelf			fIcons;
};


// What needs a look, with a button to go there
class LookList : public BView {
public:
	struct Row {
		IconName		icon;
		BString			name;
		BString			note;
		BMessage		message;	// for the game's window
	};
	static	const int			kRows = 4;

								LookList();

			void				Set(const std::vector<Row>& rows);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MessageReceived(BMessage* message);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();
	virtual	void				DoLayout();

private:
			BRect				_Row(int row) const;

			std::vector<Row>	fRows;
			BButton*			fButtons[kRows];
			IconShelf			fIcons;
};


// Rows that can be chosen, under a line with the names of the columns
class StatsTable : public BGroupView {
public:
	struct Column {
		BString			name;
		float			width;		// a part of the whole
		alignment		side;
	};
	struct Row {
		IconName		icon;
		int				id;
		int				stars;		// in the column of the stars, or 0
		std::vector<BString> cells;

		bool operator==(const Row& other) const
			{ return icon == other.icon && id == other.id
				&& stars == other.stars && cells == other.cells; }
	};

								StatsTable(const std::vector<Column>& columns,
									int starColumn, BMessage* message);
				// that is sent when another row is chosen, and with "open"
				// for a double click or Enter

			void				Set(const std::vector<Row>& rows);
			int					Chosen() const;
				// its id, or -1
			void				SetTarget(BHandler* target);

	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();

private:
	class Head;
	class Body;

			Body*				fBody;
};


#endif	// STATS_PARTS_H
