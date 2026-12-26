/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Small things that the windows of several apps need.
 */
#ifndef APP_PARTS_H
#define APP_PARTS_H


#include <InterfaceDefs.h>
#include <Messenger.h>
#include <String.h>
#include <Slider.h>
#include <Window.h>

#include <functional>


class BBitmap;
class BMessage;

namespace BAppearanceKit {
	class BChromeView;
	class BToolButton;
}


extern const char* const kAppName;
	// each app says how it is called

float		px(float value);
	// a size at font size 12, for the size of the plain font
rgb_color	quiet(color_which background, color_which text);
	// for a text that matters less
void		warn(const char* text, status_t status = B_OK);

// A file in the settings folder of the person; the folder of the file is
// made when it is not there. "" when there is no such folder.
BString		settings_file(const char* name);
// B_ENTRY_NOT_FOUND when there is no such file yet.
status_t	read_message(const BString& path, BMessage* message);
// Replaces the file in one step.
status_t	write_message(const BString& path, const BMessage& message);
// Puts a file that cannot be read aside, so that it is not written over.
void		keep_damaged_file(const BString& path);

// Glass behind the window and these parts of it. A card in such a part, and
// what is on it, stays as it is. Call it after Show().
void		show_glass(BWindow* window, BView* const* parts, int32 count);

// A picture of side x side pixels with what "draw" draws, and nothing behind
// it. The caller deletes it.
BBitmap*	draw_bitmap(float side, const std::function<void(BView*)>& draw);

// Gives a button with a text the symbol, in the colour of its text.
void		set_symbol(BAppearanceKit::BToolButton* button, int32 glyph);

// Puts the program "file", which lies beside the app, in the Deskbar under
// this name, or takes it out.
void		show_in_deskbar(const char* name, const char* file, bool show);


// BSlider::Draw() fills what is around its bar, which would be a box on the
// glass.
class GlassSlider : public BSlider {
public:
								GlassSlider(const char* name,
									BMessage* message, int32 lowest,
									int32 highest);

	virtual	void				Draw(BRect updateRect);
};


// Sits in front of the main window, on glass.
class SideWindow : public BWindow {
public:
								SideWindow(BWindow* main, const char* title);

	virtual	void				Show();

protected:
			BAppearanceKit::BChromeView* Content() const
									{ return fContent; }
			void				Tell(BMessage& message);
			void				Place();
				// when the window is laid out

private:
			BAppearanceKit::BChromeView* fContent;
			BMessenger			fMain;
			BRect				fMainFrame;
};


#endif	// APP_PARTS_H
