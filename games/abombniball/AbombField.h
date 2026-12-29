/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of Abombniball: the floor, the bombs and the ball. It has two
 * looks, of R5 and of 2001.
 */
#ifndef ABOMB_FIELD_H
#define ABOMB_FIELD_H


#include <ActionField.h>

#include "AbombGame.h"


class AbombField : public ActionField {
public:
	// For FieldEvents() of the window; the lower bits are the events of
	// AbombGame.
	enum {
		kTick = 1 << 8,
		kBegun = 1 << 9
	};

								AbombField();
	virtual						~AbombField();

			void				Start(int level, int64 best);
			void				SetOldLook(bool old);
			bool				IsOldLook() const { return fOld; }

			// From a key or a controller; also starts the clock.
			void				Go(AbombGame::Direction direction,
									bool jump);
			// The next move is a jump, or no longer.
			void				ToggleJump();
			void				PauseOrGoOn();

	struct Status {
		bool		waits;
			// for the first move
		int			bombs;
		bool		hasJumps;
			// at the start of the level
		int			jumps;
		int			points;
		unsigned	end;
	};
			Status				GetStatus();

	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();
	virtual	bool				FittingSize(BSize& size);

protected:
	virtual	void				LayoutField();
	virtual	bool				DrawField(bigtime_t now, float alpha,
									Atlas& atlas, std::vector<Quad>& quads,
									SceneState& state);
	virtual	bool				FieldKey(char key);
	virtual	void				FieldMouseDown(BPoint where,
									uint32 buttons);

private:
	// Everything in units of the view, for one size of the squares
	struct Shape {
		float			unit;
		float			step;
		float			gap;
		float			padding;
		float			board;
		float			width;
		float			height;
	};
			Shape				_ShapeIn(float width, float height) const;

	struct Scene {
		bigtime_t			now;
		float				alpha;
		Atlas&				atlas;
		std::vector<Quad>&	quads;
	};

			void				_Play(bigtime_t now, float passed);
			bool				_IsShowing(bigtime_t now) const;
			BPoint				_Middle(float x, float y) const;
			BRect				_Square(int x, int y) const;
			bool				_DrawTile(Scene& scene, int x, int y,
									int tile, float left) const;
			bool				_DrawFloor(Scene& scene) const;
			bool				_DrawBombs(Scene& scene) const;
			void				_DrawTargets(Scene& scene) const;
			bool				_DrawBall(Scene& scene) const;
			bool				_DrawBlast(Scene& scene) const;
			bool				_DrawNotes(Scene& scene) const;
			bool				_DrawPanel(Scene& scene) const;

			AbombGame			fGame;
			int					fLevel;
			int64				fBest;
			bool				fOld;
			bool				fWaits;
			bool				fJumpNext;
			int					fTicked;
				// the last second that was heard
			bigtime_t			fGone[AbombGame::kSide * AbombGame::kSide];
			unsigned char		fGoneTile[AbombGame::kSide
									* AbombGame::kSide];
			bigtime_t			fDefusedAt;
			BPoint				fDefusedWhere;
			int					fEarned;
			bigtime_t			fRefused;
			bigtime_t			fEndAt;

			BRect				fArea;
			BPoint				fOrigin;
			float				fUnit;
			float				fStep;
			float				fSide;
};


#endif	// ABOMB_FIELD_H
