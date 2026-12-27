/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How fast the time goes, with a picture for each speed.
 */
#ifndef SPEED_CONTROL_H
#define SPEED_CONTROL_H


#include <Bitmap.h>

#include <Control.h>

#include <memory>


// The speed of now, with a menu of all speeds. With high contrast it is a shape
// in one color.
class SpeedControl : public BControl {
public:
								SpeedControl(BMessage* message);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* drag);
	virtual	bool				GetToolTipAt(BPoint point, BToolTip** _tip);
	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();
	virtual	BSize				MaxSize();

	static	const int32			kSpeeds = 6;	// pause and five speeds

private:
			void				_MakePictures();
			void				_DrawShape(float x, float y);
			void				_ShowMenu();

			std::unique_ptr<BBitmap> fPictures[kSpeeds];
			float				fScale;
			bool				fInside;
			bool				fOpen;		// its menu
};


#endif	// SPEED_CONTROL_H
