/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * All of the tower, small, and what the window shows of it.
 */
#ifndef MAP_VIEW_H
#define MAP_VIEW_H


#include <View.h>

#include "Grip.h"
#include "Scene.h"


class BBitmap;
class TowerView;


class MapView : public BView {
public:
								MapView(TowerView* tower);
	virtual						~MapView();

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

			void				SetSize(BSize size);
			void				Refresh();
			// Only what the window shows of it
			void				ShowLooks();

private:
			void				_Go(BPoint where);

			TowerView*			fTower;
			BBitmap*			fBitmap;
			View				fSeen;
			BSize				fPixels;
			BSize				fSize;
			int					fTop;		// the highest floor on the map
			Grip				fGrip;
};


#endif	// MAP_VIEW_H
