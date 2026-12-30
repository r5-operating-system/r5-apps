/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of Atomic Tanks: the hills with the tanks, in the new look and
 * in the look of 2000, and the shop.
 */
#ifndef TANK_FIELD_H
#define TANK_FIELD_H


#include <GameField.h>

#include "TankGame.h"


class TankField : public GameField {
public:
	// Besides those of TankGame::Advance()
	enum {
		kBought = 1 << 16,
		kStatus = 1 << 17
			// something for the top or the controls changed
	};

								TankField();
	virtual						~TankField();

			bool				Start(const TankGame::Setup& setup,
									uint32 random);
			// The game as it is; it changes only in the render thread and
			// in this class.
			TankGame			Game();
			// Whether something still flies, or goes up in smoke.
			bool				IsBusy();
			// Whether a person has to aim and fire now.
			bool				IsPersonsTurn();
			// As it was when nothing flew
			BString				Kept();
			bool				Restore(const char* text);

			void				SetOldLook(bool old);
			bool				IsOldLook() const { return fOld; }

			// For the person who has the turn
			void				Aim(int angle, int power);
			void				Turn(int angle, int power);
				// by this much
			void				ChooseWeapon(int weapon);
			void				StepWeapon(int step);
			void				RaiseShield(int shield);
				// or kNobody: the best one
			void				Fire();
			// After a round
			void				GoOn();
			// In the shop
			void				BuyHere(bool giveBack);

	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();
	virtual	bool				FittingSize(BSize& size);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);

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
	enum {
		kColumns = 4,
		kReadyPlace = TankGame::kItemCount,
		kMostDots = 400
	};

	struct Scene {
		bigtime_t		now;
		float			alpha;
		Atlas&			atlas;
		std::vector<Quad>& quads;
	};

	struct Boom {
		TankGame::Blast	blast;
		bigtime_t		start;
	};

			bool				_IsPersonsTurn() const;
			bool				_IsHurried() const;
			void				_Forget();
			void				_AfterChange();
			void				_AimAt(BPoint where);
			void				_Buy(int item, bool giveBack);
			void				_FinishShopping();
			float				_High() const;
			float				_Bar() const;

			void				_Play(bigtime_t now, float passed);
			void				_Think(bigtime_t now);

			// From the units of the game to those of the view
			BPoint				_At(float x, float y) const;
			BRect				_ItemFrame(int item) const;
			BRect				_ReadyFrame() const;
			int					_ItemAt(BPoint where) const;

			BRect				_Picture(Scene& scene, const char* key,
									int number, float side) const;
			bool				_Stretch(Scene& scene, BRect source,
									BRect frame, float top, float bottom,
									float alpha) const;
			bool				_Text(Scene& scene, const char* text,
									const BFont& font, rgb_color color,
									float left, float middle,
									float most) const;
			bool				_DrawSky(Scene& scene);
			bool				_DrawGround(Scene& scene);
			bool				_DrawTank(Scene& scene, int index);
			void				_DrawAim(Scene& scene);
			void				_DrawShots(Scene& scene);
			void				_DrawBooms(Scene& scene);
			bool				_DrawBar(Scene& scene);
			bool				_DrawShop(Scene& scene);
			bool				_DrawItem(Scene& scene, int item);

			TankGame			fGame;
			std::string			fKept;
			bool				fOld;
			float				fUnit;
				// of the view for one of the game

			bigtime_t			fLast;
				// frame
			std::vector<Boom>	fBooms;
			std::vector<BPoint>	fDots;
				// where the last shot went
			float				fDotTime;
			bigtime_t			fRestAt;
				// everything is over then

			bool				fPlanned;
				// the computer has made up its mind
			TankGame::Plan		fPlan;
			bigtime_t			fThinkStart;
			int					fFromAngle;
			int					fFromPower;

			bool				fDragging;
			int					fCursor;
				// in the shop
};


#endif	// TANK_FIELD_H
