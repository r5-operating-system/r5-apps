/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What can be built, in five groups of cards.
 */
#ifndef BUILD_PALETTE_H
#define BUILD_PALETTE_H


#include <GroupView.h>

#include <vector>

#include "World.h"


class BCardLayout;
class BStringView;
class Shelf;

namespace BAppearanceKit {
	class BChoiceCard;
	class BSegmentedControl;
}


enum {
	kMsgChoose = 'choo'			// "kind", and "lift" true for a lift
};


class BuildPalette : public BGroupView {
public:
								BuildPalette();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

			void				SetPictures(Shelf& shelf, float scale);
			// What can be had now
			void				SetStars(int stars);
			void				ChooseNothing();

private:
	struct Entry {
		int								kind;
		bool							lift;
		BAppearanceKit::BChoiceCard*	card;
	};

			BAppearanceKit::BSegmentedControl* fGroups;
			BStringView*		fTitle;
			BCardLayout*		fPages;
			std::vector<Entry>	fEntries;
			int					fStars;
};


#endif	// BUILD_PALETTE_H
