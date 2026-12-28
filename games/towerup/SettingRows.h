/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rows of a page with choices: a title, and at the right a switch, a
 * slider or a menu.
 */
#ifndef SETTING_ROWS_H
#define SETTING_ROWS_H


#include <Control.h>
#include <GroupView.h>
#include <String.h>

#include <vector>


class BButton;


// With a line below the title, or without
class SwitchRow : public BControl {
public:
								SwitchRow(const char* title,
									const char* note = NULL,
									BMessage* message = NULL);

			void				SetSizes(float width);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 count);
	virtual	void				MakeFocus(bool focus);

private:
			void				_Turn();

			BString				fTitle;
			BString				fNote;
};


// From 0 to 100; it sends its message while the knob moves.
class SliderRow : public BControl {
public:
								SliderRow(const char* title,
									BMessage* message);

			void				SetSizes(float width, float slider);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* drag);
	virtual	void				MouseUp(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 count);
	virtual	void				MakeFocus(bool focus);

private:
			float				_Side() const;
			void				_SetAt(float x);
			void				_Change(int32 value);

			BString				fTitle;
			float				fSlider;
			bool				fPulls;
};


// Its message has the number of what was chosen as "be:value", like that of a
// control.
class MenuRow : public BGroupView {
public:
								MenuRow(const char* title,
									const BMessage& message);

			void				AddChoice(const char* label, int32 value);
			// An other text for one that is there
			void				SetChoice(int32 value, const char* label);
			void				SetValue(int32 value);
			void				SetTarget(BHandler* target)
									{ fTarget = target; }
			void				SetSizes(float width, float menu);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
	struct Choice {
		BString		label;
		int32		value;
	};

			void				_ShowLabel();

			BMessage			fMessage;
			BHandler*			fTarget;
			BButton*			fButton;
			std::vector<Choice>	fChoices;
			int32				fValue;
};


#endif	// SETTING_ROWS_H
