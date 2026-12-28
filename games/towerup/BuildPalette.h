/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What can be built, in groups of cards.
 */
#ifndef BUILD_PALETTE_H
#define BUILD_PALETTE_H


#include <GroupView.h>
#include <String.h>

#include <vector>

#include "IconButton.h"
#include "Panel.h"
#include "World.h"


class BControl;
class Shelf;

namespace BAppearanceKit {
	class BChoiceCard;
}


enum {
	kMsgChoose = 'choo',		// "kind", and "lift" true for a lift; "look" of
							// a piece of art
	kMsgCardsBack = 'cbak',
	kMsgCardsForward = 'cfwd'
};


class BuildPalette : public BGroupView {
public:
								BuildPalette();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				ScrollTo(BPoint where);
	virtual	void				DoLayout();

			// The buttons beside the cards, for when they do not all fit
			void				SetArrows(BControl* back,
									BControl* forward);

	static	int					CountGroups();
	static	const char*			GroupName(int group);
	static	IconName			GroupIcon(int group);
	// Below its large icon in the bar
	static	const char*			GroupShortName(int group);
			void				ShowGroup(int group);

			// For the keyboard: a ring round one of the cards
			void				MoveMark(int step);
				// 0: the first
			bool				HasMark() const
									{ return fRow != NULL
										&& fRow->Marked() != NULL; }
			void				ClearMark();
			// False for one that cannot be had yet
			bool				ChooseMarked();

			void				SetPictures(Shelf& shelf, float scale);
			// False after another font too
			bool				HasPictures() const { return fHasPictures; }
			void				ForgetPictures() { fHasPictures = false; }
			// What can be had now
			void				SetStars(int stars);
			// Homes are let and not sold.
			void				SetRented(bool rented);
			bool				IsRented() const { return fRented; }
			// Has homes on its cards
	static	bool				HasHomes(int group);
			void				ChooseNothing();

			// The prices, when the currency is another
			void				ShowPrices() { _SetSummaries(); }

private:
	struct Entry {
		int								kind;
		bool							lift;
		int								look;	// or -1
		BAppearanceKit::BChoiceCard*	card;
	};

			void				_SetSizes();
			int					_PictureWidth(float scale) const;
			void				_SetArrows();
			void				_SetSummaries();

			std::vector<MarkGroup*> fGroups;
			MarkGroup*			fRow;		// that shows, or NULL
			std::vector<Entry>	fEntries;
			float				fCardWidth;
			int					fStars;
			bool				fRented;
			bool				fHasPictures;
			BControl*			fBack;
			BControl*			fForward;
};


#endif	// BUILD_PALETTE_H
