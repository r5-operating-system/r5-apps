/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What is in the small panels of version 1.4: the keys that build, the
 * explanation and the celebration.
 */
#ifndef PLAY_PANELS_H
#define PLAY_PANELS_H


#include <GroupView.h>
#include <String.h>

#include <vector>


class BButton;
class GlassLabel;


enum {
	kMsgGuideStop = 'gdst',
	kMsgGuideSkip = 'gdsk',
	kMsgFeastPhoto = 'ftph',
	kMsgFeastGo = 'ftgo'
};


// The name of the tower on the bar, in the color of the tab of a window
class NameTab : public BView {
public:
								NameTab();

			void				SetName(const char* name);
			// Longer names are cut off.
			void				SetMost(float width);

	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();
	virtual	void				MessageReceived(BMessage* message);

private:
			BString				fName;
			float				fMost;
};


// Keys, each with what it does
class KeyBar : public BView {
public:
								KeyBar();

			// Which arrows do something, and what Enter does
			void				Set(bool sideways, bool upward,
									const char* enter);

	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
	struct Key {
		BString	cap;
		BString	text;
	};

			float				_CapWidth(const Key& key) const;

			std::vector<Key>	fKeys;
};


// One step of the explanation
class GuideView : public BGroupView {
public:
								GuideView();

			void				SetStep(int step);
			void				SetSizes();

private:
			GlassLabel*			fTitle;
			GlassLabel*			fCount;
			GlassLabel*			fText;
			BView*				fBar;
			BButton*			fStop;
			BButton*			fSkip;
			int					fStep;
};


// The building became a true Tower.
class FeastView : public BGroupView {
public:
								FeastView();

			void				Set(const BString& tower, int people);
			void				SetSizes();

private:
			GlassLabel*			fTitle;
			GlassLabel*			fText;
			BView*				fStars;
			BButton*			fPicture;
			BButton*			fGo;
};


#endif	// PLAY_PANELS_H
