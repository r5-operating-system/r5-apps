/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The panel in which the player takes a picture of the tower.
 */
#ifndef PHOTO_VIEW_H
#define PHOTO_VIEW_H


#include <GroupView.h>
#include <Messenger.h>
#include <String.h>


class BButton;
class BCheckBox;
class BStringView;
class PhotoMaker;
class PhotoPreview;
class TowerView;

namespace BAppearanceKit {
	class BAccentButton;
	class BSegmentedControl;
}


enum {
	kMsgPhotoSave = 'phsv',		// the window asks where
	kMsgPhotoClose = 'phcl',
	kMsgPhotoSaved = 'phok'		// "status"
};


class PhotoView : public BGroupView {
public:
								PhotoView(TowerView* tower);
	virtual						~PhotoView();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

			// Another font
			void				SetSizes();
			// Shows a preview of the tower with this name.
			void				Start(const BString& name);
			// Lets go of it
			void				Stop();
			// "directory" and "name" of a file panel; kMsgPhotoSaved goes to
			// `target` afterwards.
			void				Save(const BMessage& where,
									const BMessenger& target);

private:
			void				_Ask();
			void				_Fill(BMessage& message) const;

			PhotoMaker*			fMaker;
			BString				fName;
			int32				fAsked;		// the number of the last preview
			PhotoPreview*		fPreview;
			BAppearanceKit::BSegmentedControl* fWhole;
			BAppearanceKit::BSegmentedControl* fLight;
			BCheckBox*			fNamed;
			BButton*			fCancel;
			BAppearanceKit::BAccentButton* fSave;
};


#endif	// PHOTO_VIEW_H
