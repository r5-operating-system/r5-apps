/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How fast the time goes, with a picture for each speed.
 */
#ifndef SPEED_CONTROL_H
#define SPEED_CONTROL_H


#include <SegmentedControl.h>


// R5's segmented control has labels and the line icons of libr5icons; pause
// and the arrows are drawn here, in the color of a label.
class SpeedControl : public BAppearanceKit::BSegmentedControl {
public:
								SpeedControl(BMessage* message);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);
	virtual	bool				GetToolTipAt(BPoint point, BToolTip** _tip);

	static	const int32			kSpeeds = 4;	// pause and three speeds

private:
			void				_SetSizes();
};


#endif	// SPEED_CONTROL_H
