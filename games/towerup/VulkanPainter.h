/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Draws the same items as Canvas, with Vulkan: in a view of R5, or without
 * one for tests/towerup_vulkan.cpp. libvulkan is opened at run time.
 */
#ifndef VULKAN_PAINTER_H
#define VULKAN_PAINTER_H


#include <string>
#include <vector>

#include "Canvas.h"


class BView;


class VulkanPainter {
public:
	enum Result {
		kDrawn = 0,
		kLater,			// no size, or no image yet: try again
		kFailed			// Canvas must go on
	};

								VulkanPainter();
								~VulkanPainter();

			// The view must be in a window that is shown. Without a view it
			// draws `width` by `height` pixels for ReadBack(). Refuses a
			// processor that acts as a graphics card, unless `anyDevice`.
			bool				Init(BView* view, int width, int height,
									bool anyDevice = false);
			const std::string&	DeviceName() const;
			int					Width() const;
			int					Height() const;

			// The view has another size.
			bool				Resize();
			Result				Draw(const std::vector<Item>& still,
									const std::vector<Item>& moving);
			// Not with a view
			bool				ReadBack(std::vector<uint32_t>& pixels);

private:
								VulkanPainter(const VulkanPainter&);
			VulkanPainter&		operator=(const VulkanPainter&);

			struct Private;
			Private*			fPrivate;
};


#endif	// VULKAN_PAINTER_H
