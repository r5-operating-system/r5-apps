/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Draws the same items as Canvas, with Vulkan. How it opens libvulkan,
 * chooses a device and keeps the swapchain follows R5's Doubles
 * (r5os:distro/apps/doubles/VulkanRenderer.cpp). That one has a single
 * small picture; here every Picture is an image of its own, with its sizes.
 */


#include "VulkanPainter.h"

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_r5.h>

#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <unordered_map>

#include "tower_spv.h"


namespace {


const int kFrames = 2;			// on their way at the same time
const uint32_t kMaxImages = 8;
const uint32_t kMaxQuads = 32768;
const uint32_t kMaxPictures = 1024;
const int kForgetAfter = 900;	// images on the screen
const uint64_t kSecond = 1000000000ull;


struct Quad {
	float	to[4];
	float	from[4];
	float	light[4];
	float	color[4];
	float	color2[4];
	float	how[4];
};


struct Run {
	const Picture*	first;
	const Picture*	second;
	uint32_t		from;
	uint32_t		count;
};


struct Buffer {
	VkBuffer		buffer;
	VkDeviceMemory	memory;
	void*			mapped;
};


struct Texture {
	std::weak_ptr<const Picture> picture;
	VkImage			image;
	VkDeviceMemory	memory;
	VkImageView		view;
	VkDescriptorSet	set;
	int				used;
};


struct Turn {
	VkCommandBuffer	commands;
	VkFence			done;
	VkSemaphore		ready;
	Buffer			quads;
	std::vector<Buffer> uploads;
};


int
device_rank(VkPhysicalDeviceType type)
{
	switch (type) {
		case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
			return 5;
		case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
			return 4;
		case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
			return 3;
		case VK_PHYSICAL_DEVICE_TYPE_OTHER:
			return 2;
		default:
			return 1;
	}
}


void
set_color(float to[4], uint32_t color)
{
	for (int i = 0; i < 4; i++)
		to[i] = (color >> (i == 3 ? 24 : 16 - 8 * i) & 255) / 255.0f;
}


}	// namespace


#define TOWER_INSTANCE_CALLS(X) \
	X(DestroyInstance) \
	X(EnumeratePhysicalDevices) \
	X(GetPhysicalDeviceProperties) \
	X(GetPhysicalDeviceQueueFamilyProperties) \
	X(GetPhysicalDeviceMemoryProperties) \
	X(CreateDevice) \
	X(GetDeviceProcAddr)

// Only with a view
#define TOWER_SURFACE_CALLS(X) \
	X(GetPhysicalDeviceSurfaceSupportKHR) \
	X(GetPhysicalDeviceSurfaceCapabilitiesKHR) \
	X(GetPhysicalDeviceSurfaceFormatsKHR) \
	X(DestroySurfaceKHR)

#define TOWER_SWAPCHAIN_CALLS(X) \
	X(CreateSwapchainKHR) \
	X(DestroySwapchainKHR) \
	X(GetSwapchainImagesKHR) \
	X(AcquireNextImageKHR) \
	X(QueuePresentKHR)

#define TOWER_DEVICE_CALLS(X) \
	X(DestroyDevice) \
	X(GetDeviceQueue) \
	X(DeviceWaitIdle) \
	X(QueueSubmit) \
	X(CreateImageView) \
	X(DestroyImageView) \
	X(CreateFramebuffer) \
	X(DestroyFramebuffer) \
	X(CreateRenderPass) \
	X(DestroyRenderPass) \
	X(CreateShaderModule) \
	X(DestroyShaderModule) \
	X(CreatePipelineLayout) \
	X(DestroyPipelineLayout) \
	X(CreateGraphicsPipelines) \
	X(DestroyPipeline) \
	X(CreateDescriptorSetLayout) \
	X(DestroyDescriptorSetLayout) \
	X(CreateDescriptorPool) \
	X(DestroyDescriptorPool) \
	X(AllocateDescriptorSets) \
	X(FreeDescriptorSets) \
	X(UpdateDescriptorSets) \
	X(CreateSampler) \
	X(DestroySampler) \
	X(CreateImage) \
	X(DestroyImage) \
	X(GetImageMemoryRequirements) \
	X(BindImageMemory) \
	X(CreateBuffer) \
	X(DestroyBuffer) \
	X(GetBufferMemoryRequirements) \
	X(BindBufferMemory) \
	X(AllocateMemory) \
	X(FreeMemory) \
	X(MapMemory) \
	X(CreateCommandPool) \
	X(DestroyCommandPool) \
	X(AllocateCommandBuffers) \
	X(BeginCommandBuffer) \
	X(EndCommandBuffer) \
	X(ResetCommandBuffer) \
	X(CmdBeginRenderPass) \
	X(CmdEndRenderPass) \
	X(CmdBindPipeline) \
	X(CmdBindDescriptorSets) \
	X(CmdBindVertexBuffers) \
	X(CmdPushConstants) \
	X(CmdDraw) \
	X(CmdSetViewport) \
	X(CmdSetScissor) \
	X(CmdPipelineBarrier) \
	X(CmdCopyBufferToImage) \
	X(CmdCopyImageToBuffer) \
	X(CreateFence) \
	X(DestroyFence) \
	X(WaitForFences) \
	X(ResetFences) \
	X(CreateSemaphore) \
	X(DestroySemaphore)


struct VulkanPainter::Private {
	void*						library = NULL;
	PFN_vkGetInstanceProcAddr	GetInstanceProcAddr = NULL;
#define DECLARE(name) PFN_vk##name name = NULL;
	TOWER_INSTANCE_CALLS(DECLARE)
	TOWER_SURFACE_CALLS(DECLARE)
	TOWER_SWAPCHAIN_CALLS(DECLARE)
	TOWER_DEVICE_CALLS(DECLARE)
#undef DECLARE

	VkInstance					instance = VK_NULL_HANDLE;
	VkSurfaceKHR				surface = VK_NULL_HANDLE;
	VkPhysicalDevice			gpu = VK_NULL_HANDLE;
	VkPhysicalDeviceMemoryProperties memory = {};
	VkDevice					device = VK_NULL_HANDLE;
	VkQueue						queue = VK_NULL_HANDLE;
	uint32_t					family = 0;
	std::string					name;
	VkFormat					format = VK_FORMAT_B8G8R8A8_UNORM;
	VkColorSpaceKHR				colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

	VkRenderPass				pass = VK_NULL_HANDLE;
	VkDescriptorSetLayout		setLayout = VK_NULL_HANDLE;
	VkPipelineLayout			layout = VK_NULL_HANDLE;
	VkPipeline					pipeline = VK_NULL_HANDLE;
	VkDescriptorPool			sets = VK_NULL_HANDLE;
	VkSampler					sampler = VK_NULL_HANDLE;
	VkCommandPool				pool = VK_NULL_HANDLE;
	Turn						turns[kFrames] = {};
	int							turn = 0;
	int							time = 0;

	std::unordered_map<const Picture*, Texture> textures;
	PictureRef					blank;	// for what has no picture
	std::vector<Quad>			quads;
	std::vector<Run>			runs;

	VkSwapchainKHR				chain = VK_NULL_HANDLE;
	uint32_t					width = 0;
	uint32_t					height = 0;
	uint32_t					imageCount = 0;
	VkImage						images[kMaxImages] = {};
	VkImageView					views[kMaxImages] = {};
	VkFramebuffer				framebuffers[kMaxImages] = {};
	VkSemaphore					drawn[kMaxImages] = {};
	VkDeviceMemory				ownMemory = VK_NULL_HANDLE;
	Buffer						readBack = {};

	bool		OpenLibrary(BView* view);
	bool		PickDevice(bool anyDevice);
	int			MemoryType(uint32_t bits, VkMemoryPropertyFlags wanted);
	bool		MakeBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
					Buffer& buffer);
	void		DeleteBuffer(Buffer& buffer);
	bool		MakeImage(uint32_t imageWidth, uint32_t imageHeight,
					uint32_t levels, VkImageUsageFlags usage, VkImage& image,
					VkDeviceMemory& imageMemory);
	bool		MakePass();
	bool		MakePipeline();
	bool		MakeTurns();
	bool		MakeOwnImage(int ownWidth, int ownHeight);
	VkResult	MakeSwapchain();
	bool		MakeFramebuffers();
	void		DeleteTargets(bool keepChain);
	void		DeleteTexture(Texture& texture);
	bool		Upload(const PictureRef& picture, Turn& now);
	void		ForgetTextures();
	void		Add(const Item& item);
	void		Record(Turn& now, uint32_t image);
};


bool
VulkanPainter::Private::OpenLibrary(BView* view)
{
	library = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
	if (library == NULL)
		return false;
	GetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)dlsym(library,
		"vkGetInstanceProcAddr");
	if (GetInstanceProcAddr == NULL)
		return false;
	const PFN_vkCreateInstance create = (PFN_vkCreateInstance)
		GetInstanceProcAddr(NULL, "vkCreateInstance");
	if (create == NULL)
		return false;
	const char* const names[] = { VK_KHR_SURFACE_EXTENSION_NAME,
		VK_RFIVE_VIEW_SURFACE_EXTENSION_NAME };
	VkApplicationInfo app = {};
	app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	app.pApplicationName = "TowerUp";
	app.apiVersion = VK_API_VERSION_1_0;
	VkInstanceCreateInfo info = {};
	info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	info.pApplicationInfo = &app;
	info.enabledExtensionCount = view != NULL ? 2 : 0;
	info.ppEnabledExtensionNames = names;
	if (create(&info, NULL, &instance) != VK_SUCCESS)
		return false;
#define LOAD(name) \
	name = (PFN_vk##name)GetInstanceProcAddr(instance, "vk" #name); \
	if (name == NULL) \
		return false;
	TOWER_INSTANCE_CALLS(LOAD)
	if (view == NULL)
		return true;
	TOWER_SURFACE_CALLS(LOAD)
#undef LOAD
	const PFN_vkCreateViewSurfaceRFIVE makeSurface
		= (PFN_vkCreateViewSurfaceRFIVE)GetInstanceProcAddr(instance,
			"vkCreateViewSurfaceRFIVE");
	VkViewSurfaceCreateInfoRFIVE surfaceInfo = {};
	surfaceInfo.sType = VK_STRUCTURE_TYPE_VIEW_SURFACE_CREATE_INFO_RFIVE;
	surfaceInfo.view = view;
	return makeSurface != NULL
		&& makeSurface(instance, &surfaceInfo, NULL, &surface) == VK_SUCCESS;
}


bool
VulkanPainter::Private::PickDevice(bool anyDevice)
{
	uint32_t count = 0;
	EnumeratePhysicalDevices(instance, &count, NULL);
	std::vector<VkPhysicalDevice> all(count);
	if (count == 0
		|| EnumeratePhysicalDevices(instance, &count, all.data()) < 0) {
		return false;
	}
	int best = 0;
	for (uint32_t i = 0; i < count; i++) {
		VkPhysicalDeviceProperties properties;
		GetPhysicalDeviceProperties(all[i], &properties);
		if (!anyDevice
			&& properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
			// Canvas does the same with less work.
			continue;
		}
		uint32_t families = 0;
		GetPhysicalDeviceQueueFamilyProperties(all[i], &families, NULL);
		std::vector<VkQueueFamilyProperties> queues(families);
		GetPhysicalDeviceQueueFamilyProperties(all[i], &families,
			queues.data());
		for (uint32_t which = 0; which < families; which++) {
			VkBool32 shows = VK_TRUE;
			if (surface != VK_NULL_HANDLE
				&& GetPhysicalDeviceSurfaceSupportKHR(all[i], which, surface,
					&shows) != VK_SUCCESS) {
				shows = VK_FALSE;
			}
			if ((queues[which].queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0
				|| shows != VK_TRUE) {
				continue;
			}
			const int rank = device_rank(properties.deviceType);
			if (rank > best) {
				best = rank;
				gpu = all[i];
				family = which;
				name = properties.deviceName;
			}
			break;
		}
	}
	if (gpu == VK_NULL_HANDLE)
		return false;
	GetPhysicalDeviceMemoryProperties(gpu, &memory);

	if (surface != VK_NULL_HANDLE) {
		uint32_t formatCount = 0;
		GetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &formatCount, NULL);
		std::vector<VkSurfaceFormatKHR> formats(formatCount);
		if (formatCount == 0
			|| GetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &formatCount,
				formats.data()) < 0) {
			return false;
		}
		// The colors are ready for the screen: not an sRGB format.
		bool found = false;
		for (const VkSurfaceFormatKHR& each : formats) {
			if (!found && (each.format == VK_FORMAT_B8G8R8A8_UNORM
					|| each.format == VK_FORMAT_R8G8B8A8_UNORM)) {
				format = each.format;
				colorSpace = each.colorSpace;
				found = true;
			}
		}
		if (!found)
			return false;
	}

	const float priority = 1;
	VkDeviceQueueCreateInfo queueInfo = {};
	queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queueInfo.queueFamilyIndex = family;
	queueInfo.queueCount = 1;
	queueInfo.pQueuePriorities = &priority;
	const char* const extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
	VkDeviceCreateInfo info = {};
	info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	info.queueCreateInfoCount = 1;
	info.pQueueCreateInfos = &queueInfo;
	info.enabledExtensionCount = surface != VK_NULL_HANDLE ? 1 : 0;
	info.ppEnabledExtensionNames = &extension;
	if (CreateDevice(gpu, &info, NULL, &device) != VK_SUCCESS)
		return false;
#define LOAD(name) \
	name = (PFN_vk##name)GetDeviceProcAddr(device, "vk" #name); \
	if (name == NULL) \
		return false;
	TOWER_DEVICE_CALLS(LOAD)
	if (surface != VK_NULL_HANDLE) {
		TOWER_SWAPCHAIN_CALLS(LOAD)
	}
#undef LOAD
	GetDeviceQueue(device, family, 0, &queue);
	return true;
}


int
VulkanPainter::Private::MemoryType(uint32_t bits,
	VkMemoryPropertyFlags wanted)
{
	for (uint32_t i = 0; i < memory.memoryTypeCount; i++) {
		if ((bits & (1u << i)) != 0
			&& (memory.memoryTypes[i].propertyFlags & wanted) == wanted) {
			return i;
		}
	}
	return -1;
}


bool
VulkanPainter::Private::MakeBuffer(VkDeviceSize size,
	VkBufferUsageFlags usage, Buffer& buffer)
{
	VkBufferCreateInfo info = {};
	info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	info.size = size;
	info.usage = usage;
	if (CreateBuffer(device, &info, NULL, &buffer.buffer) != VK_SUCCESS)
		return false;
	VkMemoryRequirements needs;
	GetBufferMemoryRequirements(device, buffer.buffer, &needs);
	const int type = MemoryType(needs.memoryTypeBits,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
			| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	VkMemoryAllocateInfo allocate = {};
	allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocate.allocationSize = needs.size;
	allocate.memoryTypeIndex = type;
	return type >= 0
		&& AllocateMemory(device, &allocate, NULL, &buffer.memory)
			== VK_SUCCESS
		&& BindBufferMemory(device, buffer.buffer, buffer.memory, 0)
			== VK_SUCCESS
		&& MapMemory(device, buffer.memory, 0, VK_WHOLE_SIZE, 0,
			&buffer.mapped) == VK_SUCCESS;
}


void
VulkanPainter::Private::DeleteBuffer(Buffer& buffer)
{
	if (buffer.buffer != VK_NULL_HANDLE)
		DestroyBuffer(device, buffer.buffer, NULL);
	if (buffer.memory != VK_NULL_HANDLE)
		FreeMemory(device, buffer.memory, NULL);
	buffer = Buffer();
}


bool
VulkanPainter::Private::MakeImage(uint32_t imageWidth, uint32_t imageHeight,
	uint32_t levels, VkImageUsageFlags usage, VkImage& image,
	VkDeviceMemory& imageMemory)
{
	VkImageCreateInfo info = {};
	info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	info.imageType = VK_IMAGE_TYPE_2D;
	info.format = VK_FORMAT_B8G8R8A8_UNORM;
	info.extent.width = imageWidth;
	info.extent.height = imageHeight;
	info.extent.depth = 1;
	info.mipLevels = levels;
	info.arrayLayers = 1;
	info.samples = VK_SAMPLE_COUNT_1_BIT;
	info.tiling = VK_IMAGE_TILING_OPTIMAL;
	info.usage = usage;
	if (CreateImage(device, &info, NULL, &image) != VK_SUCCESS)
		return false;
	VkMemoryRequirements needs;
	GetImageMemoryRequirements(device, image, &needs);
	int type = MemoryType(needs.memoryTypeBits,
		VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
	if (type < 0)
		type = MemoryType(needs.memoryTypeBits, 0);
	VkMemoryAllocateInfo allocate = {};
	allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocate.allocationSize = needs.size;
	allocate.memoryTypeIndex = type;
	return type >= 0
		&& AllocateMemory(device, &allocate, NULL, &imageMemory) == VK_SUCCESS
		&& BindImageMemory(device, image, imageMemory, 0) == VK_SUCCESS;
}


bool
VulkanPainter::Private::MakePass()
{
	VkAttachmentDescription target = {};
	target.format = format;
	target.samples = VK_SAMPLE_COUNT_1_BIT;
	target.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	target.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	target.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	target.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	target.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	target.finalLayout = surface != VK_NULL_HANDLE
		? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
		: VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
	const VkAttachmentReference reference = { 0,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
	VkSubpassDescription subpass = {};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &reference;
	VkSubpassDependency order[2] = {};
	order[0].srcSubpass = VK_SUBPASS_EXTERNAL;
	order[0].dstSubpass = 0;
	order[0].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	order[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	order[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	order[1].srcSubpass = 0;
	order[1].dstSubpass = VK_SUBPASS_EXTERNAL;
	order[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	order[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	order[1].dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
	order[1].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
	VkRenderPassCreateInfo info = {};
	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	info.attachmentCount = 1;
	info.pAttachments = &target;
	info.subpassCount = 1;
	info.pSubpasses = &subpass;
	info.dependencyCount = surface != VK_NULL_HANDLE ? 1 : 2;
	info.pDependencies = order;
	return CreateRenderPass(device, &info, NULL, &pass) == VK_SUCCESS;
}


bool
VulkanPainter::Private::MakePipeline()
{
	VkSamplerCreateInfo samplerInfo = {};
	samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	samplerInfo.magFilter = VK_FILTER_LINEAR;
	samplerInfo.minFilter = VK_FILTER_LINEAR;
	samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.maxLod = VK_LOD_CLAMP_NONE;
	if (CreateSampler(device, &samplerInfo, NULL, &sampler) != VK_SUCCESS)
		return false;

	VkDescriptorSetLayoutBinding binding = {};
	binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	binding.descriptorCount = 1;
	binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	VkDescriptorSetLayoutCreateInfo setInfo = {};
	setInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	setInfo.bindingCount = 1;
	setInfo.pBindings = &binding;
	if (CreateDescriptorSetLayout(device, &setInfo, NULL, &setLayout)
			!= VK_SUCCESS) {
		return false;
	}
	const VkDescriptorPoolSize size = {
		VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kMaxPictures };
	VkDescriptorPoolCreateInfo poolInfo = {};
	poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	poolInfo.maxSets = kMaxPictures;
	poolInfo.poolSizeCount = 1;
	poolInfo.pPoolSizes = &size;
	if (CreateDescriptorPool(device, &poolInfo, NULL, &sets) != VK_SUCCESS)
		return false;

	const VkDescriptorSetLayout both[] = { setLayout, setLayout };
	const VkPushConstantRange range = { VK_SHADER_STAGE_VERTEX_BIT, 0,
		2 * sizeof(float) };
	VkPipelineLayoutCreateInfo layoutInfo = {};
	layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	layoutInfo.setLayoutCount = 2;
	layoutInfo.pSetLayouts = both;
	layoutInfo.pushConstantRangeCount = 1;
	layoutInfo.pPushConstantRanges = &range;
	if (CreatePipelineLayout(device, &layoutInfo, NULL, &layout)
			!= VK_SUCCESS) {
		return false;
	}

	VkShaderModule modules[2] = {};
	const size_t sizes[] = { sizeof(kTowerVertSpv), sizeof(kTowerFragSpv) };
	const uint32_t* const codes[] = { kTowerVertSpv, kTowerFragSpv };
	VkPipelineShaderStageCreateInfo stages[2] = {};
	bool good = true;
	for (int i = 0; i < 2 && good; i++) {
		VkShaderModuleCreateInfo info = {};
		info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		info.codeSize = sizes[i];
		info.pCode = codes[i];
		good = CreateShaderModule(device, &info, NULL, &modules[i])
			== VK_SUCCESS;
		stages[i].sType
			= VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[i].stage = i == 0 ? VK_SHADER_STAGE_VERTEX_BIT
			: VK_SHADER_STAGE_FRAGMENT_BIT;
		stages[i].module = modules[i];
		stages[i].pName = "main";
	}

	const VkVertexInputBindingDescription quad = { 0, sizeof(Quad),
		VK_VERTEX_INPUT_RATE_INSTANCE };
	VkVertexInputAttributeDescription parts[6];
	for (uint32_t i = 0; i < 6; i++) {
		parts[i] = { i, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
			(uint32_t)(i * 4 * sizeof(float)) };
	}
	VkPipelineVertexInputStateCreateInfo input = {};
	input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	input.vertexBindingDescriptionCount = 1;
	input.pVertexBindingDescriptions = &quad;
	input.vertexAttributeDescriptionCount = 6;
	input.pVertexAttributeDescriptions = parts;
	VkPipelineInputAssemblyStateCreateInfo assembly = {};
	assembly.sType
		= VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	VkPipelineViewportStateCreateInfo viewport = {};
	viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewport.viewportCount = 1;
	viewport.scissorCount = 1;
	VkPipelineRasterizationStateCreateInfo raster = {};
	raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	raster.lineWidth = 1;
	VkPipelineMultisampleStateCreateInfo samples = {};
	samples.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	samples.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	VkPipelineColorBlendAttachmentState blend = {};
	blend.blendEnable = VK_TRUE;
	blend.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
	blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT
		| VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	VkPipelineColorBlendStateCreateInfo blends = {};
	blends.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blends.attachmentCount = 1;
	blends.pAttachments = &blend;
	const VkDynamicState later[] = { VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR };
	VkPipelineDynamicStateCreateInfo dynamic = {};
	dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamic.dynamicStateCount = 2;
	dynamic.pDynamicStates = later;

	VkGraphicsPipelineCreateInfo info = {};
	info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	info.stageCount = 2;
	info.pStages = stages;
	info.pVertexInputState = &input;
	info.pInputAssemblyState = &assembly;
	info.pViewportState = &viewport;
	info.pRasterizationState = &raster;
	info.pMultisampleState = &samples;
	info.pColorBlendState = &blends;
	info.pDynamicState = &dynamic;
	info.layout = layout;
	info.renderPass = pass;
	good = good && CreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &info,
		NULL, &pipeline) == VK_SUCCESS;
	for (const VkShaderModule module : modules) {
		if (module != VK_NULL_HANDLE)
			DestroyShaderModule(device, module, NULL);
	}
	return good;
}


bool
VulkanPainter::Private::MakeTurns()
{
	VkCommandPoolCreateInfo poolInfo = {};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	poolInfo.queueFamilyIndex = family;
	if (CreateCommandPool(device, &poolInfo, NULL, &pool) != VK_SUCCESS)
		return false;
	for (Turn& each : turns) {
		VkCommandBufferAllocateInfo allocate = {};
		allocate.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocate.commandPool = pool;
		allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocate.commandBufferCount = 1;
		VkFenceCreateInfo fence = {};
		fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
		VkSemaphoreCreateInfo semaphore = {};
		semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		if (AllocateCommandBuffers(device, &allocate, &each.commands)
				!= VK_SUCCESS
			|| CreateFence(device, &fence, NULL, &each.done) != VK_SUCCESS
			|| CreateSemaphore(device, &semaphore, NULL, &each.ready)
				!= VK_SUCCESS
			|| !MakeBuffer(kMaxQuads * sizeof(Quad),
				VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, each.quads)) {
			return false;
		}
	}
	const uint32_t white = 0xffffffff;
	blank = make_picture(&white, 1, 1, 4, false, 0, 0);
	return true;
}


bool
VulkanPainter::Private::MakeOwnImage(int ownWidth, int ownHeight)
{
	width = ownWidth;
	height = ownHeight;
	imageCount = 1;
	return MakeImage(width, height, 1, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
			| VK_IMAGE_USAGE_TRANSFER_SRC_BIT, images[0], ownMemory)
		&& MakeBuffer((VkDeviceSize)width * height * 4,
			VK_BUFFER_USAGE_TRANSFER_DST_BIT, readBack)
		&& MakeFramebuffers();
}


VkResult
VulkanPainter::Private::MakeSwapchain()
{
	VkSurfaceCapabilitiesKHR can;
	VkResult result = GetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface,
		&can);
	if (result != VK_SUCCESS)
		return result;
	if (can.currentExtent.width == 0 || can.currentExtent.height == 0
		|| can.currentExtent.width == UINT32_MAX) {
		return VK_ERROR_OUT_OF_DATE_KHR;
	}
	uint32_t wanted = std::max(3u, can.minImageCount);
	if (can.maxImageCount > 0)
		wanted = std::min(wanted, can.maxImageCount);
	const VkSwapchainKHR old = chain;
	VkSwapchainCreateInfoKHR info = {};
	info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	info.surface = surface;
	info.minImageCount = wanted;
	info.imageFormat = format;
	info.imageColorSpace = colorSpace;
	info.imageExtent = can.currentExtent;
	info.imageArrayLayers = 1;
	info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
	info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
	info.clipped = VK_TRUE;
	info.oldSwapchain = old;
	chain = VK_NULL_HANDLE;
	result = CreateSwapchainKHR(device, &info, NULL, &chain);
	if (old != VK_NULL_HANDLE)
		DestroySwapchainKHR(device, old, NULL);
	if (result != VK_SUCCESS) {
		chain = VK_NULL_HANDLE;
		return result;
	}
	width = can.currentExtent.width;
	height = can.currentExtent.height;
	uint32_t count = 0;
	result = GetSwapchainImagesKHR(device, chain, &count, NULL);
	if (result != VK_SUCCESS || count > kMaxImages)
		return VK_ERROR_INITIALIZATION_FAILED;
	result = GetSwapchainImagesKHR(device, chain, &count, images);
	if (result != VK_SUCCESS)
		return result;
	imageCount = count;
	return MakeFramebuffers() ? VK_SUCCESS : VK_ERROR_INITIALIZATION_FAILED;
}


bool
VulkanPainter::Private::MakeFramebuffers()
{
	for (uint32_t i = 0; i < imageCount; i++) {
		VkImageViewCreateInfo view = {};
		view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		view.image = images[i];
		view.viewType = VK_IMAGE_VIEW_TYPE_2D;
		view.format = format;
		view.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		if (CreateImageView(device, &view, NULL, &views[i]) != VK_SUCCESS)
			return false;
		VkFramebufferCreateInfo info = {};
		info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		info.renderPass = pass;
		info.attachmentCount = 1;
		info.pAttachments = &views[i];
		info.width = width;
		info.height = height;
		info.layers = 1;
		// A semaphore for each image: showing one may still wait for that
		// of an earlier turn.
		VkSemaphoreCreateInfo semaphore = {};
		semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		if (CreateFramebuffer(device, &info, NULL, &framebuffers[i])
				!= VK_SUCCESS
			|| CreateSemaphore(device, &semaphore, NULL, &drawn[i])
				!= VK_SUCCESS) {
			return false;
		}
	}
	return true;
}


void
VulkanPainter::Private::DeleteTargets(bool keepChain)
{
	DeviceWaitIdle(device);
	for (uint32_t i = 0; i < kMaxImages; i++) {
		if (framebuffers[i] != VK_NULL_HANDLE)
			DestroyFramebuffer(device, framebuffers[i], NULL);
		if (views[i] != VK_NULL_HANDLE)
			DestroyImageView(device, views[i], NULL);
		if (drawn[i] != VK_NULL_HANDLE)
			DestroySemaphore(device, drawn[i], NULL);
		framebuffers[i] = VK_NULL_HANDLE;
		views[i] = VK_NULL_HANDLE;
		drawn[i] = VK_NULL_HANDLE;
	}
	if (surface == VK_NULL_HANDLE) {
		if (images[0] != VK_NULL_HANDLE)
			DestroyImage(device, images[0], NULL);
		if (ownMemory != VK_NULL_HANDLE)
			FreeMemory(device, ownMemory, NULL);
		DeleteBuffer(readBack);
	}
	imageCount = 0;
	if (!keepChain && chain != VK_NULL_HANDLE) {
		DestroySwapchainKHR(device, chain, NULL);
		chain = VK_NULL_HANDLE;
	}
}


void
VulkanPainter::Private::DeleteTexture(Texture& texture)
{
	if (texture.set != VK_NULL_HANDLE)
		FreeDescriptorSets(device, sets, 1, &texture.set);
	if (texture.view != VK_NULL_HANDLE)
		DestroyImageView(device, texture.view, NULL);
	if (texture.image != VK_NULL_HANDLE)
		DestroyImage(device, texture.image, NULL);
	if (texture.memory != VK_NULL_HANDLE)
		FreeMemory(device, texture.memory, NULL);
	texture = Texture();
}


bool
VulkanPainter::Private::Upload(const PictureRef& picture, Turn& now)
{
	const auto found = textures.find(picture.get());
	if (found != textures.end()) {
		if (found->second.picture.lock() == picture) {
			found->second.used = time;
			return true;
		}
		// Another picture that has the place of one that is gone
		DeviceWaitIdle(device);
		DeleteTexture(found->second);
		textures.erase(found);
	}
	if (textures.size() >= kMaxPictures)
		return false;

	Texture& texture = textures[picture.get()];
	texture = Texture();
	texture.picture = picture;
	texture.used = time;
	const std::vector<Picture::Level>& levels = picture->levels;
	if (!MakeImage(levels[0].width, levels[0].height, levels.size(),
			VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
			texture.image, texture.memory)) {
		return false;
	}
	VkImageViewCreateInfo view = {};
	view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	view.image = texture.image;
	view.viewType = VK_IMAGE_VIEW_TYPE_2D;
	view.format = VK_FORMAT_B8G8R8A8_UNORM;
	view.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0,
		(uint32_t)levels.size(), 0, 1 };
	VkDescriptorSetAllocateInfo allocate = {};
	allocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	allocate.descriptorPool = sets;
	allocate.descriptorSetCount = 1;
	allocate.pSetLayouts = &setLayout;
	if (CreateImageView(device, &view, NULL, &texture.view) != VK_SUCCESS
		|| AllocateDescriptorSets(device, &allocate, &texture.set)
			!= VK_SUCCESS) {
		return false;
	}
	const VkDescriptorImageInfo image = { sampler, texture.view,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
	VkWriteDescriptorSet write = {};
	write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	write.dstSet = texture.set;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	write.pImageInfo = &image;
	UpdateDescriptorSets(device, 1, &write, 0, NULL);

	size_t bytes = 0;
	for (const Picture::Level& level : levels)
		bytes += level.pixels.size() * 4;
	now.uploads.push_back(Buffer());
	Buffer& buffer = now.uploads.back();
	if (!MakeBuffer(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, buffer))
		return false;
	std::vector<VkBufferImageCopy> copies;
	size_t at = 0;
	for (const Picture::Level& level : levels) {
		memcpy((uint8_t*)buffer.mapped + at, &level.pixels[0],
			level.pixels.size() * 4);
		VkBufferImageCopy copy = {};
		copy.bufferOffset = at;
		copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT,
			(uint32_t)copies.size(), 0, 1 };
		copy.imageExtent = { (uint32_t)level.width, (uint32_t)level.height,
			1 };
		copies.push_back(copy);
		at += level.pixels.size() * 4;
	}
	VkImageMemoryBarrier barrier = {};
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = texture.image;
	barrier.subresourceRange = view.subresourceRange;
	CmdPipelineBarrier(now.commands, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
		VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
	CmdCopyBufferToImage(now.commands, buffer.buffer, texture.image,
		VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, copies.size(), &copies[0]);
	barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
	barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	CmdPipelineBarrier(now.commands, VK_PIPELINE_STAGE_TRANSFER_BIT,
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1,
		&barrier);
	return true;
}


// Lets go of what the shelf no longer has, or nobody saw for a while.
void
VulkanPainter::Private::ForgetTextures()
{
	for (auto each = textures.begin(); each != textures.end();) {
		const int ago = time - each->second.used;
		if (ago > kForgetAfter
			|| (ago > kFrames && each->second.picture.expired())) {
			DeleteTexture(each->second);
			each = textures.erase(each);
		} else
			each++;
	}
}


void
VulkanPainter::Private::Add(const Item& item)
{
	if (item.kind == kDrawFrame) {
		const Frame& to = item.to;
		const float w = item.size;
		const Frame sides[] = {
			{ to.left, to.top, to.right, to.top + w },
			{ to.left, to.bottom - w, to.right, to.bottom },
			{ to.left, to.top + w, to.left + w, to.bottom - w },
			{ to.right - w, to.top + w, to.right, to.bottom - w }
		};
		Item line(item);
		line.kind = kDrawFill;
		line.color2 = line.color;
		for (const Frame& side : sides) {
			line.to = side;
			Add(line);
		}
		return;
	}
	const bool shows = item.kind == kDrawPicture;
	if ((shows && item.picture == NULL) || item.to.right <= 0
		|| item.to.bottom <= 0 || item.to.left >= width
		|| item.to.top >= height || item.to.right <= item.to.left
		|| item.to.bottom <= item.to.top || quads.size() >= kMaxQuads) {
		return;
	}
	const Picture* first = shows ? item.picture.get() : NULL;
	const bool blends = shows && item.second != NULL && item.mix > 0;
	const Picture* second = blends ? item.second.get() : first;
	if (!shows && !runs.empty()) {
		// Any picture will do.
		first = runs.back().first;
		second = runs.back().second;
	}
	if (runs.empty() || runs.back().first != first
		|| runs.back().second != second) {
		runs.push_back({ first, second, (uint32_t)quads.size(), 0 });
	}
	runs.back().count++;

	Quad quad = {};
	quad.to[0] = item.to.left;
	quad.to[1] = item.to.top;
	quad.to[2] = item.to.right;
	quad.to[3] = item.to.bottom;
	if (shows) {
		quad.from[0] = item.from.left / item.picture->width;
		quad.from[1] = item.from.top / item.picture->height;
		quad.from[2] = item.from.right / item.picture->width;
		quad.from[3] = item.from.bottom / item.picture->height;
	}
	for (int i = 0; i < 3; i++)
		quad.light[i] = item.light[2 - i];
	quad.light[3] = item.alpha;
	set_color(quad.color, item.color);
	set_color(quad.color2, item.color2);
	quad.how[0] = item.kind;
	quad.how[1] = blends ? item.mix : 0;
	quad.how[2] = item.size;
	quad.how[3] = item.mirror ? 1 : 0;
	quads.push_back(quad);
}


void
VulkanPainter::Private::Record(Turn& now, uint32_t image)
{
	const VkClearValue clear = {};
	VkRenderPassBeginInfo info = {};
	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.renderPass = pass;
	info.framebuffer = framebuffers[image];
	info.renderArea.extent = { width, height };
	info.clearValueCount = 1;
	info.pClearValues = &clear;
	CmdBeginRenderPass(now.commands, &info, VK_SUBPASS_CONTENTS_INLINE);
	const VkViewport viewport = { 0, 0, (float)width, (float)height, 0, 1 };
	const VkRect2D all = { { 0, 0 }, { width, height } };
	CmdSetViewport(now.commands, 0, 1, &viewport);
	CmdSetScissor(now.commands, 0, 1, &all);
	CmdBindPipeline(now.commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
	const VkDeviceSize start = 0;
	CmdBindVertexBuffers(now.commands, 0, 1, &now.quads.buffer, &start);
	const float size[] = { (float)width, (float)height };
	CmdPushConstants(now.commands, layout, VK_SHADER_STAGE_VERTEX_BIT, 0,
		sizeof(size), size);
	for (const Run& run : runs) {
		const auto first = textures.find(run.first != NULL ? run.first
			: blank.get());
		const auto second = textures.find(run.second != NULL ? run.second
			: blank.get());
		if (first == textures.end() || second == textures.end())
			continue;
		const VkDescriptorSet both[] = { first->second.set,
			second->second.set };
		CmdBindDescriptorSets(now.commands, VK_PIPELINE_BIND_POINT_GRAPHICS,
			layout, 0, 2, both, 0, NULL);
		CmdDraw(now.commands, 6, run.count, 0, run.from);
	}
	CmdEndRenderPass(now.commands);
	if (surface != VK_NULL_HANDLE)
		return;
	VkBufferImageCopy copy = {};
	copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
	copy.imageExtent = { width, height, 1 };
	CmdCopyImageToBuffer(now.commands, images[0],
		VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readBack.buffer, 1, &copy);
}


// #pragma mark -


VulkanPainter::VulkanPainter()
	:
	fPrivate(new Private)
{
}


VulkanPainter::~VulkanPainter()
{
	Private& d = *fPrivate;
	// Every call was loaded when there is a queue.
	if (d.queue != VK_NULL_HANDLE) {
		d.DeleteTargets(false);
		for (auto& each : d.textures)
			d.DeleteTexture(each.second);
		for (Turn& turn : d.turns) {
			for (Buffer& buffer : turn.uploads)
				d.DeleteBuffer(buffer);
			d.DeleteBuffer(turn.quads);
			if (turn.ready != VK_NULL_HANDLE)
				d.DestroySemaphore(d.device, turn.ready, NULL);
			if (turn.done != VK_NULL_HANDLE)
				d.DestroyFence(d.device, turn.done, NULL);
		}
		if (d.pool != VK_NULL_HANDLE)
			d.DestroyCommandPool(d.device, d.pool, NULL);
		if (d.sets != VK_NULL_HANDLE)
			d.DestroyDescriptorPool(d.device, d.sets, NULL);
		if (d.pipeline != VK_NULL_HANDLE)
			d.DestroyPipeline(d.device, d.pipeline, NULL);
		if (d.layout != VK_NULL_HANDLE)
			d.DestroyPipelineLayout(d.device, d.layout, NULL);
		if (d.setLayout != VK_NULL_HANDLE)
			d.DestroyDescriptorSetLayout(d.device, d.setLayout, NULL);
		if (d.sampler != VK_NULL_HANDLE)
			d.DestroySampler(d.device, d.sampler, NULL);
		if (d.pass != VK_NULL_HANDLE)
			d.DestroyRenderPass(d.device, d.pass, NULL);
	}
	if (d.device != VK_NULL_HANDLE && d.DestroyDevice != NULL)
		d.DestroyDevice(d.device, NULL);
	if (d.surface != VK_NULL_HANDLE)
		d.DestroySurfaceKHR(d.instance, d.surface, NULL);
	if (d.instance != VK_NULL_HANDLE && d.DestroyInstance != NULL)
		d.DestroyInstance(d.instance, NULL);
	if (d.library != NULL)
		dlclose(d.library);
	delete fPrivate;
}


bool
VulkanPainter::Init(BView* view, int width, int height, bool anyDevice)
{
	Private& d = *fPrivate;
	if (!d.OpenLibrary(view) || !d.PickDevice(anyDevice) || !d.MakePass()
		|| !d.MakePipeline() || !d.MakeTurns()) {
		return false;
	}
	return view != NULL ? Resize() : d.MakeOwnImage(width, height);
}


const std::string&
VulkanPainter::DeviceName() const
{
	return fPrivate->name;
}


int
VulkanPainter::Width() const
{
	return fPrivate->width;
}


int
VulkanPainter::Height() const
{
	return fPrivate->height;
}


bool
VulkanPainter::Resize()
{
	Private& d = *fPrivate;
	d.DeleteTargets(true);
	const VkResult result = d.MakeSwapchain();
	if (result == VK_ERROR_OUT_OF_DATE_KHR) {
		// No size now; Draw() tries again.
		d.DeleteTargets(false);
		return true;
	}
	return result == VK_SUCCESS;
}


VulkanPainter::Result
VulkanPainter::Draw(const std::vector<Item>& still,
	const std::vector<Item>& moving)
{
	Private& d = *fPrivate;
	const bool shows = d.surface != VK_NULL_HANDLE;
	if (shows && d.chain == VK_NULL_HANDLE) {
		if (!Resize())
			return kFailed;
		if (d.chain == VK_NULL_HANDLE)
			return kLater;
	}
	Turn& now = d.turns[d.turn];
	const VkResult waited = d.WaitForFences(d.device, 1, &now.done, VK_TRUE,
		5 * kSecond);
	if (waited != VK_SUCCESS)
		return kFailed;
	uint32_t image = 0;
	VkResult result = VK_SUCCESS;
	if (shows) {
		result = d.AcquireNextImageKHR(d.device, d.chain, kSecond, now.ready,
			VK_NULL_HANDLE, &image);
		if (result == VK_ERROR_OUT_OF_DATE_KHR)
			return Resize() ? kLater : kFailed;
		if (result == VK_TIMEOUT || result == VK_NOT_READY)
			return kLater;
		if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
			return kFailed;
	}
	const bool old = result == VK_SUBOPTIMAL_KHR;

	d.time++;
	for (Buffer& buffer : now.uploads)
		d.DeleteBuffer(buffer);
	now.uploads.clear();
	d.ForgetTextures();
	d.ResetCommandBuffer(now.commands, 0);
	VkCommandBufferBeginInfo begin = {};
	begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	if (d.BeginCommandBuffer(now.commands, &begin) != VK_SUCCESS)
		return kFailed;

	d.quads.clear();
	d.runs.clear();
	if (!d.Upload(d.blank, now))
		return kFailed;
	for (const std::vector<Item>* const items : { &still, &moving }) {
		for (const Item& item : *items) {
			if (item.kind == kDrawPicture && ((item.picture != NULL
						&& !d.Upload(item.picture, now))
					|| (item.second != NULL && item.mix > 0
						&& !d.Upload(item.second, now)))) {
				return kFailed;
			}
			d.Add(item);
		}
	}
	if (!d.quads.empty()) {
		memcpy(now.quads.mapped, &d.quads[0], d.quads.size()
			* sizeof(Quad));
	}
	d.Record(now, image);
	if (d.EndCommandBuffer(now.commands) != VK_SUCCESS)
		return kFailed;

	d.ResetFences(d.device, 1, &now.done);
	const VkPipelineStageFlags stage
		= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	VkSubmitInfo submit = {};
	submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submit.waitSemaphoreCount = shows ? 1 : 0;
	submit.pWaitSemaphores = &now.ready;
	submit.pWaitDstStageMask = &stage;
	submit.commandBufferCount = 1;
	submit.pCommandBuffers = &now.commands;
	submit.signalSemaphoreCount = shows ? 1 : 0;
	submit.pSignalSemaphores = &d.drawn[image];
	if (d.QueueSubmit(d.queue, 1, &submit, now.done) != VK_SUCCESS)
		return kFailed;
	d.turn = (d.turn + 1) % kFrames;
	if (!shows)
		return kDrawn;

	VkPresentInfoKHR present = {};
	present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	present.waitSemaphoreCount = 1;
	present.pWaitSemaphores = &d.drawn[image];
	present.swapchainCount = 1;
	present.pSwapchains = &d.chain;
	present.pImageIndices = &image;
	result = d.QueuePresentKHR(d.queue, &present);
	if (old || result == VK_SUBOPTIMAL_KHR
		|| result == VK_ERROR_OUT_OF_DATE_KHR) {
		return Resize() ? kDrawn : kFailed;
	}
	return result == VK_SUCCESS ? kDrawn : kFailed;
}


bool
VulkanPainter::ReadBack(std::vector<uint32_t>& pixels)
{
	Private& d = *fPrivate;
	if (d.readBack.mapped == NULL
		|| d.DeviceWaitIdle(d.device) != VK_SUCCESS) {
		return false;
	}
	pixels.resize((size_t)d.width * d.height);
	memcpy(&pixels[0], d.readBack.mapped, pixels.size() * 4);
	return true;
}
