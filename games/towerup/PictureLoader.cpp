/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Reads the pictures beside the program with the Translation Kit.
 */


#include "PictureLoader.h"

#include <Application.h>
#include <Bitmap.h>
#include <Roster.h>
#include <TranslationUtils.h>

#include <memory>


PictureLoader::PictureLoader()
{
	app_info info;
	BPath path;
	if (be_app->GetAppInfo(&info) == B_OK && path.SetTo(&info.ref) == B_OK
		&& path.GetParent(&path) == B_OK) {
		fFolder.SetTo(path.Path(), "pictures");
	}
}


BPath
PictureLoader::PathOf(const std::string& path) const
{
	return BPath(fFolder.Path(), (path + ".webp").c_str());
}


PictureRef
PictureLoader::Read(const std::string& path, bool cut, int scale, int finest)
{
	if (fFolder.InitCheck() != B_OK)
		return PictureRef();
	const BPath whole(PathOf(path));
	const std::unique_ptr<BBitmap> bitmap(
		BTranslationUtils::GetBitmapFile(whole.Path()));
	if (bitmap == NULL || bitmap->InitCheck() != B_OK
		|| (bitmap->ColorSpace() != B_RGBA32
			&& bitmap->ColorSpace() != B_RGB32)) {
		return PictureRef();
	}
	const BRect bounds = bitmap->Bounds();
	return make_picture((const uint32_t*)bitmap->Bits(),
		bounds.IntegerWidth() + 1, bounds.IntegerHeight() + 1,
		bitmap->BytesPerRow(), cut, scale, finest);
}
