/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures of people and posts, loaded in the background and kept while
 * there is room. A picture that is broken, too large or gone is simply not
 * there.
 */
#ifndef PICTURES_H
#define PICTURES_H


#include <Bitmap.h>
#include <String.h>

#include <memory>

#include "Courier.h"


typedef std::shared_ptr<BBitmap> PictureRef;


enum picture_state {
	PICTURE_READY,
	PICTURE_LOADING,
	PICTURE_MISSING
};


// Of one window: it gets the pictures, and "changed" is called in its thread
// when one has come.
class Pictures {
public:
								Pictures(BHandler* window,
									const std::function<void()>& changed);

	// A circle of "side" pixels, for the picture of a person.
			PictureRef			Person(const BString& address,
									const BString& server, float side);
	// As large as it has to be to fill "width" x "height".
			PictureRef			Preview(const BString& address,
									const BString& server, float width,
									float height,
									picture_state* _state = NULL);

private:
			PictureRef			_Get(const BString& address,
									const BString& server, float width,
									float height, bool round,
									picture_state* _state);

			std::function<void()> fChanged;
			Courier				fCourier;
};


// Reads a picture and makes it no larger than fills "width" x "height"; NULL
// when it is none, or too large to try.
BBitmap*	decode_picture(const void* data, size_t size, float width,
				float height);

// At the end of the program, when no window and no work is left and the
// application still exists: a bitmap cannot be deleted without it.
void		free_pictures();


#endif	// PICTURES_H
