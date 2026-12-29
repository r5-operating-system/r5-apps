/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of 4 Wins: a glass board, and discs that fall into it.
 */
#ifndef FOUR_FIELD_H
#define FOUR_FIELD_H


#include <GameField.h>

#include "FourGame.h"


class FourField : public GameField {
public:
	// For FieldEvents() of the window
	enum {
		kDiscDown = 1 << 0,
		kTurnDone = 1 << 1
	};

								FourField();
	virtual						~FourField();

			void				Start(int first);
			bool				Restore(int first, const std::string& moves);
			const FourGame&		Game() const { return fGame; }

			// The computer plays blue.
			void				SetComputer(bool plays);
			bool				IsComputersTurn() const;
			void				PlayComputer(FourGame::Level level,
									uint32& random);
			// Whether a disc is still falling.
			bool				IsBusy();
			bool				CanTakeBack() const;
			// Back to the person's last turn; with two, one disc.
			bool				TakeBack();
			void				ShowHint(uint32& random);

	virtual	bool				FittingSize(BSize& size);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);

protected:
	virtual	void				LayoutField();
	virtual	bool				DrawField(bigtime_t now, float alpha,
									Atlas& atlas, std::vector<Quad>& quads,
									SceneState& state);
	virtual	BRect				CardArea() const;
	virtual	bool				FieldKey(char key);
	virtual	void				MoveCursor(int32 dx, int32 dy);
	virtual	void				PressCursor();
	virtual	void				FieldMouseDown(BPoint where,
									uint32 buttons);

private:
	// Everything in units of the view, for one size of the holes
	struct Shape {
		float			unit;
		float			step;
		float			gap;
		float			padding;
		float			drop;
			// the room above the board
		float			width;
		float			height;
	};
			Shape				_ShapeIn(float width, float height) const;

			bool				_CanPlay() const;
			void				_Play(int column, bigtime_t pause);
			void				_PlayPerson(int column);
			int					_ColumnAt(BPoint where) const;
			int					_PointedColumn() const;
			BRect				_Hole(int column, float row) const;
			float				_WaitingTop() const;
			void				_AddDisc(std::vector<Quad>& quads,
									BRect hole, int player,
									float alpha) const;
			void				_AddGoal(std::vector<Quad>& quads, int column,
									bool hint, float alpha) const;
			// Where the last disc is, in rows
			float				_FallingRow(bigtime_t now,
									SceneState& state);

			FourGame			fGame;
			bool				fComputer;
			int					fHoverColumn;
				// under the mouse, or -1
			int					fCursorColumn;
			int					fHint;
				// or -1

			bool				fBusy;
			bigtime_t			fPause;
				// before the disc falls
			bigtime_t			fFallStart;
				// 0 until the first frame
			bool				fDown;

			float				fUnit;
			float				fStep;
			float				fSide;
			BPoint				fOrigin;
				// of the hole at the left top
};


#endif	// FOUR_FIELD_H
