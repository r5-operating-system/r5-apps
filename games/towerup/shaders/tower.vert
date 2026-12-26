#version 450
// SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
// SPDX-License-Identifier: MIT
//
// One thing of the tower as a rectangle: a picture, a color or a glow.

layout(push_constant) uniform Screen {
	vec2 size;
} screen;

layout(location = 0) in vec4 to;		// left, top, right, bottom
layout(location = 1) in vec4 from;		// the same in the picture, 0 to 1
layout(location = 2) in vec4 light;		// red, green, blue; alpha
layout(location = 3) in vec4 color;
layout(location = 4) in vec4 color2;
layout(location = 5) in vec4 how;		// kind, mix, size, mirror

layout(location = 0) out vec2 part;
layout(location = 1) flat out vec4 fragFrom;
layout(location = 2) flat out vec4 fragLight;
layout(location = 3) flat out vec4 fragColor;
layout(location = 4) flat out vec4 fragColor2;
layout(location = 5) flat out vec4 fragHow;


void
main()
{
	const vec2 corners[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(0, 1),
		vec2(0, 1), vec2(1, 0), vec2(1, 1));
	vec2 corner = corners[gl_VertexIndex];
	// On whole pixels, as Canvas does, so that no seam shows between rooms
	vec2 at = mix(floor(to.xy + 0.5), floor(to.zw + 0.5), corner);
	part = (at - to.xy) / (to.zw - to.xy);
	if (how.w > 0.5)
		part.x = 1.0 - part.x;
	fragFrom = from;
	fragLight = light;
	fragColor = color;
	fragColor2 = color2;
	fragHow = how;
	gl_Position = vec4(at / screen.size * 2.0 - 1.0, 0.0, 1.0);
}
