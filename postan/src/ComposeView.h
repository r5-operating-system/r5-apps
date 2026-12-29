/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Where a post is written: the text, the warning and the pictures, with the
 * button that publishes it. The window for a new post and the bar under a
 * conversation both have one.
 */
#ifndef COMPOSE_VIEW_H
#define COMPOSE_VIEW_H


#include <View.h>

#include <functional>
#include <map>
#include <memory>

#include "Client.h"
#include "Courier.h"


class BBitmap;
class BButton;
class BFilePanel;
class BScrollView;
class BStringView;

namespace BAppearanceKit {
	class BAccentButton;
	class BNote;
	class BRichTextView;
	class BTextField;
	class BToolButton;
}


class IconMenuField;
class MediaStrip;


class ComposeView : public BView {
public:
	// "bar": one line until somebody writes in it.
								ComposeView(bool bar);
	virtual						~ComposeView();

			void				SetAccount(const AccountRef& account);
			AccountRef			CurrentAccount() const { return fAccount; }

	// What it is about. A quote and a reply bring their own visibility.
			void				SetReply(const PostRef& post);
			void				SetQuote(const PostRef& post);
			void				SetEdit(const PostRef& post,
									const char* text, const char* warning);
	// The text of a post that is gone, to write it again.
			void				SetRedraft(const PostRef& post,
									const char* text, const char* warning);
			void				SetText(const char* text);
			void				SetVisibility(post_visibility visibility);

			bool				HasText() const;
				// something that would be lost, also in a reply that was
				// begun under another post
			bool				IsBusy() const
									{ return !fPublishing.IsEmpty(); }
			void				Clear();
			void				Expand();
			void				FocusText();
			IconMenuField*		VisibilityField() const
									{ return fVisibility; }

	// Something to know before publishing.
			void				ShowMessage(const char* text)
									{ _ShowError(text); }

	// The window's buttons and menus.
			void				ChooseFiles();
			bool				AddFile(const entry_ref& ref,
									const char* description = "");
				// false when it cannot go along; the view says why
			void				ToggleWarning();
			bool				HasWarning() const { return fShowWarning; }
			void				Publish();
			void				SetFinished(const std::function<void(
									const PostRef& post)>& finished)
									{ fFinished = finished; }

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
			friend class MediaStrip;

	// A reply that was begun, for when its post is opened again.
			struct Kept {
				Draft			draft;
				PostRef			reply;
				BString			startText;
				bool			showWarning;
				BString			error;
			};

			bool				_HasText() const;
			void				_Keep();
			void				_ForEachDraft(const std::function<void(
									Draft& draft)>& change);
			void				_BuildVisibilityMenu();
			void				_UpdateVisibility();
			void				_TakeDefaults();
			void				_TextChanged();
			void				_Update();
			void				_ShowError(const char* text);
			void				_Published(const Published& result);
			void				_EditDescription(int32 index);
			void				_RemoveMedia(int32 index);
			void				_LoadPicture(const BString& path);

			const bool			fBar;
			bool				fExpanded;
			bool				fBusy;
			bool				fShowWarning;
			bool				fColoring;
			bool				fKeepVisibility;
				// the person chose it, or what it is about asks for it
			BString				fPublishing;
				// which draft is on its way
			std::map<BString, Kept> fKept;
				// by the account and the post
			AccountRef			fAccount;
			Draft				fDraft;
			PostRef				fReply;
			BString				fStartText;
				// what was in it before the person wrote anything
			std::map<BString, std::shared_ptr<BBitmap>> fThumbnails;
			int32				fUploads;
			std::function<void(const PostRef&)> fFinished;

			BAppearanceKit::BTextField* fPlaceholder;
			BAppearanceKit::BTextField* fWarning;
			BAppearanceKit::BNote* fError;
			BString				fErrorText;
			BView*				fEditor;
			BAppearanceKit::BRichTextView* fText;
			BScrollView*		fScroll;
			MediaStrip*			fStrip;
			BAppearanceKit::BToolButton* fImageButton;
			BAppearanceKit::BToolButton* fWarningButton;
			IconMenuField*		fVisibility;
			BStringView*		fCounter;
			BAppearanceKit::BAccentButton* fPublish;
			std::unique_ptr<BFilePanel> fPanel;
			Courier				fCourier;
};


#endif	// COMPOSE_VIEW_H
