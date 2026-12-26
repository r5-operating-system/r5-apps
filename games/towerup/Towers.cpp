/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The towers that someone keeps: a file for each, in the settings.
 */


#include "Towers.h"

#include <Catalog.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>

#include <algorithm>

#include <R5UI.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Towers"


static const char* const kEnding = ".tower";
static const off_t kMostBytes = 64 * 1024 * 1024;


status_t
towers_folder(BPath& folder)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &folder);
	if (status == B_OK)
		status = folder.Append("TowerUp/towers");
	if (status == B_OK)
		status = create_directory(folder.Path(), 0755);
	return status;
}


std::vector<BString>
tower_names()
{
	std::vector<BString> names;
	BPath folder;
	if (towers_folder(folder) != B_OK)
		return names;
	BDirectory directory(folder.Path());
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		char leaf[B_FILE_NAME_LENGTH];
		if (!entry.IsFile() || entry.GetName(leaf) != B_OK)
			continue;
		BString name(leaf);
		if (name.EndsWith(kEnding)) {
			name.Truncate(name.Length() - strlen(kEnding));
			names.push_back(name);
		}
	}
	std::sort(names.begin(), names.end(),
		[](const BString& a, const BString& b) { return a.ICompare(b) < 0; });
	return names;
}


static status_t
tower_path(const BString& name, BPath& path)
{
	const status_t status = towers_folder(path);
	if (status != B_OK)
		return status;
	if (name.IsEmpty() || name.FindFirst('/') >= 0)
		return B_BAD_VALUE;
	BString leaf(name);
	leaf << kEnding;
	return path.Append(leaf);
}


BString
last_tower_name()
{
	BString last;
	time_t newest = 0;
	for (const BString& name : tower_names()) {
		BPath path;
		time_t changed;
		if (tower_path(name, path) == B_OK
			&& BEntry(path.Path()).GetModificationTime(&changed) == B_OK
			&& (last.IsEmpty() || changed > newest)) {
			last = name;
			newest = changed;
		}
	}
	return last;
}


BString
new_tower_name()
{
	const std::vector<BString> names = tower_names();
	const BString first(B_TRANSLATE("My tower"));
	BString name(first);
	for (int i = 2; std::find(names.begin(), names.end(), name)
			!= names.end(); i++) {
		name = first;
		name << " " << i;
	}
	return name;
}


status_t
save_tower(const BString& name, const std::string& data)
{
	BPath path;
	const status_t status = tower_path(name, path);
	return status != B_OK ? status
		: r5_replace_file(path.Path(), data.data(), data.size());
}


status_t
load_tower(const BString& name, std::string& data)
{
	BPath path;
	status_t status = tower_path(name, path);
	if (status != B_OK)
		return status;
	BFile file(path.Path(), B_READ_ONLY);
	off_t size;
	status = file.InitCheck();
	if (status == B_OK)
		status = file.GetSize(&size);
	if (status != B_OK)
		return status;
	if (size <= 0 || size > kMostBytes)
		return B_BAD_DATA;
	data.resize(size);
	return file.ReadExactly(&data[0], size);
}
