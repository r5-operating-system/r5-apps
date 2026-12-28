/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A button on glass: an icon, a short name, or the name below its icon. On, it
 * is filled with the accent color. And an icon by itself.
 */
#ifndef ICON_BUTTON_H
#define ICON_BUTTON_H


#include <Control.h>

#include <View.h>

#include <memory>


class BBitmap;


// The resources of GameIcons.rdef
enum IconName {
	kNoIcon = 0,
	kIconLobby = 204,
	kIconOffices,
	kIconHotel,
	kIconShops,
	kIconServices,
	kIconExtras,
	kIconDemolish,
	kIconTime,
	kIconMoney,
	kIconPeople,
	kIconClear,
	kIconNight,
	kIconCloudy,
	kIconRain,
	kIconSnow,
	kIconMood,
	kIconRent,
	kIconNews,
	kIconFire,
	kIconThreat,
	kIconAngry,
	kIconWish,
	kIconUnreachable,
	kIconUnderground,
	kIconWait,
	kIconHomes,
	kIconFood,
	kIconFun,
	kIconBuilding,
	kIconUpkeep,
	kIconEnergy,
	kIconFigures,
	kIconPause = 240,
	kIconSpeed1,
	kIconSpeed2,
	kIconSpeed3,
	kIconMetro,
	kIconSpeed5,
	kIconSpeed10
};


// `side` pixels wide, or NULL; the caller deletes it.
BBitmap* icon_bitmap(IconName icon, float side);


class IconView : public BView {
public:
								IconView(IconName icon, float side);
	virtual						~IconView();

			void				SetIcon(IconName icon);
			// The drawing in the middle, not the picture with its empty edges
			void				SetCentered() { fCentered = true; }

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);

private:
			void				_SetSizes();
			void				_MakePicture();

			IconName			fIcon;
			bool				fCentered = false;
			float				fGivenSide;	// with a font of 12
			float				fSide;
			float				fScale;
			std::unique_ptr<BBitmap> fPicture;
};


class IconButton : public BControl {
public:
								IconButton(IconName icon, float side,
									const char* label, BMessage* message);
	virtual						~IconButton();

			// How wide one without a label is, with the font of now
	static	float				WidthFor(float side);
			// With `name` below its icon, bold when it is on
	static	float				WidthForName(const char* name);

			// Another icon size, with the name below it or without one.
			// `width` is for a name: buttons beside each other are as wide.
			void				SetSize(float side, const char* name,
									float width);

			// It stays on after a click, until the next.
			void				SetToggle(bool toggle);
			// The explanation is about it: it looks as if it is on.
			void				SetHinted(bool hinted);
			// In a red dot at its corner; 0 shows none.
			void				SetCount(int count);

	virtual	void				SetEnabled(bool enabled);
	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);
			// None after a press until the pointer has left, as
			// BToolButton: it would cover the menu that opened.
	virtual	bool				GetToolTipAt(BPoint point, BToolTip** _tip);
	virtual	void				MessageReceived(BMessage* message);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			bool				_HasLabel() const;
			void				_SetSizes();
			void				_MakePicture();

			IconName			fIcon;
			float				fGivenSide;	// with a font of 12
			float				fSide;
			float				fNamed = 0;		// the width with a name
			std::unique_ptr<BBitmap> fPicture;
			int32				fAround = 0;	// pixels beside the picture
			float				fScale;
			bool				fToggles;
			bool				fHinted = false;
			int					fCount = 0;
			bool				fInside;
			bool				fPressed;
			bool				fNoTip;
};


#endif	// ICON_BUTTON_H
