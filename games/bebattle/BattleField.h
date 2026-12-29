/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of BeBattle: the board, who moves and what it can do, and who
 * moves next. It has two looks, of R5 and of 1999.
 */
#ifndef BATTLE_FIELD_H
#define BATTLE_FIELD_H


#include <GameField.h>

#include "BattleGame.h"
#include "BattlePictures.h"
#include "BattleTexts.h"


class BattleField : public GameField {
public:
	// For FieldEvents() of the window
	enum {
		kTurnDone = 1 << 0,
		kStepSound = 1 << 1,
		kShotSound = 1 << 2,
		kMagicSound = 1 << 3,
		kHitSound = 1 << 4,
		kHealSound = 1 << 5,
		kFallSound = 1 << 6
	};

								BattleField();
	virtual						~BattleField();

			void				Start(int groups, uint32 seed);
			bool				Restore(const BattleGame::Unit* units,
									int count, uint32 random);
			const BattleGame&	Game() const { return fGame; }

			void				SetOldLook(bool old);
			bool				IsOldLook() const { return fOld; }
			void				SetComputer(bool plays);
			// Whether a turn is still being shown.
			bool				IsBusy();
			bool				IsComputersTurn() const;
			void				PlayComputer();
			// The next one, or the one before it.
			void				StepAction(int32 step);

	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();
	virtual	bool				FittingSize(BSize& size);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);

protected:
	virtual	void				LayoutField();
	virtual	bool				DrawField(bigtime_t now, float alpha,
									Atlas& atlas, std::vector<Quad>& quads,
									SceneState& state);
	virtual	bool				FieldKey(char key);
	virtual	void				MoveCursor(int32 dx, int32 dy);
	virtual	void				PressCursor();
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

	// The times of a turn that is shown, in microseconds from its start
	struct Plan {
		bool			flies;
		int				standX;
		int				standY;
			// where the fighter stands when it does its thing
		bigtime_t		start;
		bigtime_t		arrive;
		bigtime_t		throwAt;
		bigtime_t		impact;
		bigtime_t		leave;
		bigtime_t		home;
		bigtime_t		poison;
			// 0: none
		bigtime_t		end;
	};

	// A fighter at this moment of the turn
	struct Look {
		float			x;
		float			y;
			// in squares
		BattlePictures::Frame frame;
		bool			flipped;
		float			alpha;
	};

	// What one frame draws with
	struct Scene {
		bigtime_t		now;
		bigtime_t		time;
			// in the turn
		float			alpha;
		Atlas&			atlas;
		std::vector<Quad>& quads;
	};

			bool				_CanPlay() const;
			void				_Do(int action, int x, int y,
									bigtime_t pause);
			void				_ChooseAction(int action);
			void				_ActAt(int x, int y);
			void				_MakePlan(bigtime_t pause);
			void				_ShowTurn(bigtime_t now, SceneState& state);
			void				_Sound(uint32 sound, bigtime_t at,
									bigtime_t time);

			BPoint				_Middle(float x, float y) const;
			BRect				_Square(int x, int y) const;
			bool				_SquareAt(BPoint where, int& x, int& y)
									const;
			BRect				_ActionFrame(int action) const;
			BRect				_SideFrame(float left, float top,
									float right, float bottom) const;
			bool				_Pointed(int& x, int& y) const;

			// The turn that is shown, up to `time`
			BattleGame::Unit	_UnitAt(int index, bigtime_t time) const;
			Look				_LookAt(int index, bigtime_t time) const;

			BRect				_Picture(Atlas& atlas, const BString& key,
									int& side) const;
			bool				_AddPicture(Scene& scene, BRect source,
									BPoint middle, float alpha) const;
			bool				_AddFigure(Scene& scene, int kind,
									BattlePictures::Frame frame, int player,
									bool flipped, float side, BPoint middle,
									float alpha) const;
			bool				_AddPiece(Scene& scene, int kind, int player,
									float side, BPoint middle,
									float alpha) const;
			bool				_AddSign(Scene& scene,
									BattlePictures::Sign sign, rgb_color color,
									float side, BPoint middle) const;
			bool				_AddFlyingSign(Scene& scene,
									BattlePictures::Sign sign, float side,
									BPoint middle, float alpha) const;
			bool				_AddLabel(Scene& scene, const char* text,
									BFont font, rgb_color color, float left,
									float middle, float width) const;
			bool				_AddNote(Scene& scene, const char* text,
									rgb_color color, int unit,
									bigtime_t start) const;

			bool				_DrawUnit(Scene& scene, int index) const;
			bool				_DrawUnits(Scene& scene) const;
			bool				_DrawTurn(Scene& scene) const;
			bool				_DrawNewLook(Scene& scene) const;
			bool				_DrawWho(Scene& scene) const;
			bool				_DrawActions(Scene& scene) const;
			bool				_DrawQueue(Scene& scene) const;
			bool				_DrawOldLook(Scene& scene) const;
			bool				_DrawOldBox(Scene& scene, int index,
									float top) const;

			BattleTexts			fTexts;
			BattleGame			fGame;
			bool				fOld;
			bool				fComputer;
			int					fAction;
			int					fHoverX;
				// kNobody when the mouse is not on the board
			int					fHoverY;
			int					fCursorX;
			int					fCursorY;
			bigtime_t			fRefused;

			// The turn that is shown
			bool				fBusy;
			bigtime_t			fTurnStart;
				// 0: with the next frame
			BattleGame::Turn	fTurn;
			Plan				fPlan;
			std::vector<BattleGame::Unit> fBefore;
			std::vector<int>	fOrderBefore;
			uint32				fHeard;

			float				fUnit;
			float				fStep;
				// from a square to the next one
			float				fSide;
				// of a square
			BPoint				fOrigin;
				// the first square
			BRect				fArea;
				// all of it: the board and what is beside it
};


#endif	// BATTLE_FIELD_H
