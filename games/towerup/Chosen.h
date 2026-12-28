/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The row of the people list that is chosen.
 */
#ifndef CHOSEN_H
#define CHOSEN_H


#include <stddef.h>


// A known guest is the same one when he or she comes back as another person.
// `person` becomes who the row is about now, -1 for a guest who is not here.
// -1 when it is not in the list.
template<typename Entries>
int
chosen_row(const Entries& entries, int& person, int guest)
{
	if (person < 0 && guest < 0)
		return -1;
	for (size_t i = 0; i < entries.size(); i++) {
		if (guest >= 0 ? entries[i].known == guest
				: entries[i].person == person) {
			person = entries[i].person;
			return i;
		}
	}
	return -1;
}


#endif	// CHOSEN_H
