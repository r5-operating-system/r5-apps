/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The towers that someone keeps: a file for each, in the settings.
 */
#ifndef TOWERS_H
#define TOWERS_H


#include <Path.h>
#include <String.h>

#include <string>
#include <vector>


status_t				towers_folder(BPath& folder);
std::vector<BString>	tower_names();
// "My tower", or with a number when there is one already
BString					new_tower_name();
// The one that was saved last, or an empty name
BString					last_tower_name();
status_t				save_tower(const BString& name,
							const std::string& data);
status_t				load_tower(const BString& name, std::string& data);


#endif	// TOWERS_H
