/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Reads the pictures beside the program with the Translation Kit.
 */
#ifndef PICTURE_LOADER_H
#define PICTURE_LOADER_H


#include <Path.h>

#include "Shelf.h"


class PictureLoader : public PictureReader {
public:
								PictureLoader();

	virtual	PictureRef			Read(const std::string& path, bool cut,
									int scale, int finest);
			// The file of a picture
			BPath				PathOf(const std::string& path) const;

private:
			BPath				fFolder;
};


#endif	// PICTURE_LOADER_H
