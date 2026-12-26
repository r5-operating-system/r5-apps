/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What can be built, in five groups of cards.
 */
#ifndef BUILD_PALETTE_H
#define BUILD_PALETTE_H


#include <GroupView.h>
#include <String.h>

#include <vector>

#include "World.h"


class Shelf;

namespace BAppearanceKit {
	class BChoiceCard;
}


enum {
	kMsgChoose = 'choo'			// "kind", and "lift" true for a lift
};


class BuildPalette : public BGroupView {
public:
								BuildPalette();

	virtual	void				AttachedToWindow();

	static	int					CountGroups();
	static	const char*			GroupName(int group);
			void				ShowGroup(int group);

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

			std::vector<BView*>	fGroups;
			std::vector<Entry>	fEntries;
			int					fStars;
};


#endif	// BUILD_PALETTE_H
