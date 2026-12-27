/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How fast the time goes, with a picture for each speed.
 */
#ifndef SPEED_CONTROL_H
#define SPEED_CONTROL_H


#include <Bitmap.h>

#include <memory>

#include <SegmentedControl.h>


// R5's segmented control has labels and the line icons of libr5icons; these
// four are icons of the game. With high contrast they are shapes in one
// color.
class SpeedControl : public BAppearanceKit::BSegmentedControl {
public:
								SpeedControl(BMessage* message);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				PreferredSize();
	virtual	BSize				MaxSize();
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* drag);
	virtual	bool				GetToolTipAt(BPoint point, BToolTip** _tip);

	static	const int32			kSpeeds = 4;	// pause and three speeds

private:
			float				_Width() const;
			void				_MakePictures();
			void				_DrawShapes();

			std::unique_ptr<BBitmap> fPictures[kSpeeds];
			float				fScale;
			int32				fTip;	// of which speed
};


#endif	// SPEED_CONTROL_H
