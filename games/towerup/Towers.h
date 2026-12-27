/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The towers that someone keeps: a file for each, in the settings.
 */
#ifndef TOWERS_H
#define TOWERS_H


#include <Entry.h>
#include <Path.h>
#include <String.h>

#include <time.h>

#include <string>
#include <vector>


// Keeps the copies of an earlier tower with this name in "earlier copies":
// a tower that gets the name begins without.
void				set_copies_aside(const BString& name);

status_t				towers_folder(BPath& folder);
std::vector<BString>	tower_names();
// "My tower", or with a number when there is one already
BString					new_tower_name();
// The one that was saved last, or an empty name
BString					last_tower_name();
status_t				save_tower(const BString& name,
							const std::string& data);
status_t				load_tower(const BString& name, std::string& data);
status_t				load_tower_file(const char* path, std::string& data);
// Of a tower that had to be repaired: a copy of the file as it was, in a
// folder of its own. "folder" is where it is.
status_t				keep_old_tower(const BString& name,
							const std::string& data, BPath& folder);
// Earlier saves of a tower, the last one first
struct TowerCopy {
	BPath	path;
	time_t	time;
};
std::vector<TowerCopy>	tower_copies(const BString& name);
// One more, when it is not the same as the last; at most `most` stay.
status_t				keep_copy(const BString& name,
							const std::string& data, int most);
// B_FILE_EXISTS when there is one with that name
status_t				rename_tower(const BString& from, const BString& to);
// The name when the file is in the folder of the towers, or an empty one
BString					tower_name_of(const entry_ref& ref);
// `name`, or with a number when there is one already
BString					free_tower_name(const BString& name);
// Tracker opens a tower with the game, and shows its icon.
void					install_tower_type();
// What went wrong, for a person: a sentence
BString					failure_text(status_t status);


#endif	// TOWERS_H
