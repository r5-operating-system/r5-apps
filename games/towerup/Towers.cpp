/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The towers that someone keeps: a file for each, in the settings.
 */


#include "Towers.h"
#include "World.h"

#include <Application.h>
#include <Catalog.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Mime.h>
#include <NodeInfo.h>
#include <Resources.h>

#include <stdlib.h>
#include <string.h>

#include <algorithm>

#include <R5UI.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Towers"


static const char* const kEnding = ".tower";
static const char* const kTowerType = "application/x-vnd.r5-towerup-tower";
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
		if (name.EndsWith(kEnding) && name != kEnding) {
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
free_tower_name(const BString& first)
{
	const std::vector<BString> names = tower_names();
	BString name(first);
	for (int i = 2; std::find(names.begin(), names.end(), name)
			!= names.end(); i++) {
		name = first;
		name << " " << i;
	}
	return name;
}


BString
new_tower_name()
{
	return free_tower_name(B_TRANSLATE("My tower"));
}


status_t
save_tower(const BString& name, const std::string& data)
{
	BPath path;
	const status_t status = tower_path(name, path);
	return status != B_OK ? status
		: r5_replace_file_typed(path.Path(), data.data(), data.size(),
			kTowerType);
}


status_t
load_tower(const BString& name, std::string& data)
{
	BPath path;
	const status_t status = tower_path(name, path);
	return status != B_OK ? status : load_tower_file(path.Path(), data);
}


status_t
load_tower_file(const char* path, std::string& data)
{
	BFile file(path, B_READ_ONLY);
	off_t size;
	status_t status = file.InitCheck();
	if (status == B_OK)
		status = file.GetSize(&size);
	if (status != B_OK)
		return status;
	if (size <= 0 || size > kMostBytes)
		return B_BAD_DATA;
	data.resize(size);
	return file.ReadExactly(&data[0], size);
}


status_t
keep_old_tower(const BString& name, const std::string& data, BPath& folder)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &folder);
	if (status == B_OK)
		status = folder.Append("TowerUp/repaired");
	if (status == B_OK)
		status = create_directory(folder.Path(), 0755);
	for (int i = 1; status == B_OK; i++) {
		BString leaf(name);
		if (i > 1)
			leaf << " " << i;
		leaf << kEnding;
		BPath path(folder.Path(), leaf);
		status = path.InitCheck();
		if (status != B_OK)
			break;
		if (!BEntry(path.Path()).Exists()) {
			return r5_replace_file_typed(path.Path(), data.data(),
				data.size(), kTowerType);
		}
		std::string before;
		if (load_tower_file(path.Path(), before) == B_OK && before == data)
			return B_OK;
	}
	return status;
}


static status_t
copies_folder(const BString& name, BPath& folder)
{
	if (name.IsEmpty() || name.FindFirst('/') >= 0 || name == "."
		|| name == "..") {
		return B_BAD_VALUE;
	}
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &folder);
	if (status == B_OK)
		status = folder.Append("TowerUp/copies");
	return status == B_OK ? folder.Append(name) : status;
}


std::vector<TowerCopy>
tower_copies(const BString& name)
{
	std::vector<TowerCopy> copies;
	BPath folder;
	if (copies_folder(name, folder) != B_OK)
		return copies;
	BDirectory directory(folder.Path());
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		// The name is the time, in seconds: a copied file has another one.
		char leaf[B_FILE_NAME_LENGTH];
		TowerCopy copy;
		if (!entry.IsFile() || entry.GetName(leaf) != B_OK
			|| !BString(leaf).EndsWith(kEnding)
			|| entry.GetPath(&copy.path) != B_OK) {
			continue;
		}
		copy.time = strtoll(leaf, NULL, 10);
		if (copy.time > 0)
			copies.push_back(copy);
	}
	std::sort(copies.begin(), copies.end(),
		[](const TowerCopy& a, const TowerCopy& b) {
			return a.time > b.time;
		});
	return copies;
}


status_t
keep_copy(const BString& name, const std::string& data, int most)
{
	std::vector<TowerCopy> copies = tower_copies(name);
	status_t status = B_OK;
	if (most > 0) {
		std::string last;
		if (copies.empty() || load_tower_file(copies[0].path.Path(), last)
				!= B_OK || last != data) {
			BPath folder;
			status = copies_folder(name, folder);
			if (status == B_OK)
				status = create_directory(folder.Path(), 0755);
			if (status != B_OK)
				return status;
			// Never two with one time, also when the clock was put back
			time_t now = time(NULL);
			if (!copies.empty())
				now = std::max(now, copies[0].time + 1);
			BString leaf;
			leaf << (int64)now << kEnding;
			const BPath path(folder.Path(), leaf);
			status = r5_replace_file_typed(path.Path(), data.data(),
				data.size(), kTowerType);
			if (status != B_OK)
				return status;
			copies.insert(copies.begin(), { path, now });
		}
	}
	for (size_t i = std::max(0, most); i < copies.size(); i++)
		BEntry(copies[i].path.Path()).Remove();
	return status;
}


void
set_copies_aside(const BString& name)
{
	BPath copies;
	if (copies_folder(name, copies) != B_OK || !BEntry(copies.Path()).Exists())
		return;
	BPath folder;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &folder) != B_OK
		|| folder.Append("TowerUp/earlier copies") != B_OK
		|| create_directory(folder.Path(), 0755) != B_OK) {
		return;
	}
	BPath aside(folder.Path(), name);
	for (int i = 2; aside.InitCheck() == B_OK
			&& BEntry(aside.Path()).Exists(); i++) {
		BString other(name);
		other << " " << i;
		aside.SetTo(folder.Path(), other);
	}
	if (aside.InitCheck() == B_OK)
		BEntry(copies.Path()).Rename(aside.Path());
}


status_t
rename_tower(const BString& from, const BString& to)
{
	BPath before;
	BPath after;
	status_t status = tower_path(from, before);
	if (status == B_OK)
		status = tower_path(to, after);
	if (status != B_OK)
		return status;
	if (BEntry(after.Path()).Exists())
		return B_FILE_EXISTS;
	BEntry entry(before.Path());
	// A tower that was never saved has no file yet.
	status = entry.Exists() ? entry.Rename(after.Leaf()) : B_OK;
	BPath copies;
	if (status == B_OK && copies_folder(from, copies) == B_OK) {
		// Those of an earlier tower with the new name are not of this one.
		set_copies_aside(to);
		BEntry(copies.Path()).Rename(to);
	}
	return status;
}


BString
tower_name_of(const entry_ref& ref)
{
	BPath folder;
	BEntry parent;
	BString name(ref.name);
	if (towers_folder(folder) != B_OK || !name.EndsWith(kEnding)
		|| BEntry(&ref, true).GetParent(&parent) != B_OK
		|| parent != BEntry(folder.Path(), true)) {
		return BString();
	}
	return name.Truncate(name.Length() - strlen(kEnding));
}


void
install_tower_type()
{
	BMimeType type(kTowerType);
	if (!type.IsInstalled())
		type.Install();
	type.SetShortDescription(B_TRANSLATE("TowerUp tower"));
	type.SetPreferredApp("application/x-vnd.r5-TowerUp");
	BMessage endings;
	endings.AddString("extensions", kEnding + 1);
	type.SetFileExtensions(&endings);
	// Before the one for any text, which has 0.25
	BString rule("0.90 (");
	for (int i = 1; World::Magic(i) != NULL; i++)
		rule << (i > 1 ? " | \"" : "\"") << World::Magic(i) << "\"";
	rule << ")";
	type.SetSnifferRule(rule);
	size_t size;
	const void* const icon = BApplication::AppResources()->LoadResource(
		B_VECTOR_ICON_TYPE, "BEOS:ICON", &size);
	if (icon != NULL)
		type.SetIcon((const uint8*)icon, size);

	// Those of the first version have none.
	for (const BString& name : tower_names()) {
		BPath path;
		if (tower_path(name, path) != B_OK)
			continue;
		BNode node(path.Path());
		BNodeInfo info(&node);
		char before[B_MIME_TYPE_LENGTH];
		if (info.InitCheck() == B_OK && (info.GetType(before) != B_OK
				|| strcmp(before, kTowerType) != 0)) {
			info.SetType(kTowerType);
		}
	}
}


BString
failure_text(status_t status)
{
	switch (status) {
		case B_DEVICE_FULL:
			return B_TRANSLATE("The disk is full.");
		case B_READ_ONLY_DEVICE:
			return B_TRANSLATE("The disk is read-only.");
		case B_PERMISSION_DENIED:
		case B_NOT_ALLOWED:
			return B_TRANSLATE("You don't have permission to change files "
				"there.");
		case B_NO_MEMORY:
			return B_TRANSLATE("There is not enough memory.");
		case B_NAME_TOO_LONG:
			return B_TRANSLATE("The name is too long.");
		case B_BAD_DATA:
			return B_TRANSLATE("The last good file was kept.");
		case B_FILE_EXISTS:
			return B_TRANSLATE("You already used that name.");
		default:
		{
			BString text(B_TRANSLATE("There is a problem with the disk "
				"(%error%)."));
			text.ReplaceFirst("%error%", strerror(status));
			return text;
		}
	}
}
