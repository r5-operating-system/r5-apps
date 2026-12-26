#version 450
// SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
// SPDX-License-Identifier: MIT
//
// The same as Canvas.cpp: the pictures have their color multiplied by alpha.

layout(set = 0, binding = 0) uniform sampler2D first;
layout(set = 1, binding = 0) uniform sampler2D second;

layout(location = 0) in vec2 part;
layout(location = 1) flat in vec4 from;
layout(location = 2) flat in vec4 light;
layout(location = 3) flat in vec4 color;
layout(location = 4) flat in vec4 color2;
layout(location = 5) flat in vec4 how;

layout(location = 0) out vec4 pixel;

const float kSharper = -0.35;


void
main()
{
	vec2 at = mix(from.xy, from.zw, part);
	// Outside the branches: these need the pixels beside this one.
	vec4 a = texture(first, at, kSharper);
	vec4 b = texture(second, at, kSharper);
	if (how.x < 0.5) {
		vec4 seen = mix(a, b, how.y);
		pixel = vec4(min(seen.rgb * light.rgb, vec3(1.0)), seen.a) * light.a;
	} else if (how.x < 1.5) {
		vec4 fill = mix(color, color2, clamp(part.y, 0.0, 1.0));
		float alpha = fill.a * light.a;
		pixel = vec4(fill.rgb * alpha, alpha);
	} else {
		vec2 off = part * 2.0 - 1.0;
		float left = max(0.0, 1.0 - dot(off, off));
		float glow = how.z > 1.0 ? min(1.0, left * how.z) : left * left;
		float alpha = color.a * light.a * glow;
		pixel = vec4(color.rgb * alpha, alpha);
	}
}
