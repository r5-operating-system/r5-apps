/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Follows a person: the middle of the view goes to where he or she is.
 */
#ifndef CHASE_H
#define CHASE_H


#include "Scene.h"


// Where someone is, also who is not drawn: asleep, or in a lift out of sight.
// False for who is outside the tower.
bool	place_in(const World& world, int person, float& x, float& floor);

class Chase {
public:
	// From how the view is, or from the zoom it was going to. `scale` is
	// that of the screen.
	void		Start(float zoom, float scale);
	// The player chooses the zoom.
	void		KeepZoom() { fZoom = 0; }
	// Another scale of the screen
	void		Scale(float more) { fZoom *= more; }
	// `near`: how much of the way it goes, 0 to 1
	void		Step(View& view, float x, float floor, int width, int height,
					float near);

private:
	float		fZoom = 0;		// it goes to, or 0
};


#endif	// CHASE_H
