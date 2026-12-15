#define GLFW_INCLUDE_NONE

#include "render/VulkanPresenter.hpp"
#include "render/Canvas.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstring>
#include <iostream>
#include <vector>
#include <span>

namespace {
    bool checkVk(VkResult result, const char* operation) {
        if (result == VK_SUCCESS) {
            return true;
        }

        std::cerr << operation << " failed: " << result << '\n';
        return false;
    }
}



VulkanPresenter::VulkanPresenter(int width, int height, const char* title) {
    glfwInit();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    createInstance();
    createSurface();
    createDevice();
    createSwapchain();
    pixelUploadBuffer();
    createFrameResources();
}

VkExtent2D VulkanPresenter::framebufferExtent() const {
    return swapchainExtent;
}

void VulkanPresenter::pollEvents() {
    glfwPollEvents();
}

bool VulkanPresenter::shouldClose() const {
    return glfwWindowShouldClose(window) == GLFW_TRUE;
}

bool VulkanPresenter::isKeyDown(int key) const {
    return glfwGetKey(window, key) == GLFW_PRESS;
}

void VulkanPresenter::createInstance() {
    uint32_t extensionCount = 0;
    const char** extensions =
        glfwGetRequiredInstanceExtensions(&extensionCount);

    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.enabledExtensionCount = extensionCount;
    info.ppEnabledExtensionNames = extensions;

    const VkResult result = vkCreateInstance(&info, nullptr, &instance);
}


void VulkanPresenter::createSurface() {
    const VkResult result =
        glfwCreateWindowSurface(instance, window, nullptr, &surface);
}

bool VulkanPresenter::createDevice() {
    std::uint32_t deviceCount = 0;
    if (!checkVk(
        vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr),
        "Count Vulkan devices")) {
        return false;
        }
    if (deviceCount == 0) {
        if (verbose) {
            std::cerr << "No Vulkan devices found\n";
        }
        return false;
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    if (!checkVk(
            vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()),
            "List Vulkan devices")) {
        return false;
            }
    devices.resize(deviceCount);


    for (VkPhysicalDevice candidate : devices) {
        std::uint32_t familyCount = 0;

        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, nullptr);

        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(
            candidate, &familyCount, families.data()
        );
        for (std::uint32_t i = 0; i < familyCount; ++i) {
            VkBool32 canPresent = VK_FALSE;
            const VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(
                candidate, i, surface, &canPresent
            );

            if (result == VK_SUCCESS && canPresent
                && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
                physicalDevice = candidate;
                queueFamilyIndex = i;
                break;
            }
        }
        if (physicalDevice != VK_NULL_HANDLE) {
            break;
        }
    }

    const float priority = 1.0f;

    if (physicalDevice == VK_NULL_HANDLE) {
        if (verbose) {
            std::cerr << "No graphics queue can present to this window\n";
        }
        return false;
    }


    VkDeviceQueueCreateInfo queueInfo{};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = queueFamilyIndex;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    const char* extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

    VkDeviceCreateInfo deviceInfo{};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.enabledExtensionCount = 1;
    deviceInfo.ppEnabledExtensionNames = extensions;

    if (!checkVk(
        vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device),
        "vkCreateDevice")) {
        return false;
        }

    vkGetDeviceQueue(device, queueFamilyIndex, 0, &queue);
    if (verbose) {
        std::cout << "VKdevice: " << physicalDevice << std::endl;
    }
    return true;
}

bool VulkanPresenter::createSwapchain() {
    // swapchain min images
    VkSurfaceCapabilitiesKHR caps{};

    if (!checkVk(
            vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
                physicalDevice, surface, &caps),
            "vkGetPhysicalDeviceSurfaceCapabilitiesKHR")) {
        return false;
            }
    if ((caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) == 0) {
        if (verbose) {
            std::cerr << "Swapchain images do not support transfer writes\n";
        }
        return false;
    }
    if (verbose) {
        std::cout << "Minimum swapchain images: " << caps.minImageCount << '\n';
    }



    // image format
    std::uint32_t formatCount = 0;
    if (!checkVk(
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                physicalDevice, surface, &formatCount, nullptr),
            "Count surface formats")) {
        return false;
            }

    if (formatCount == 0) {
        if (verbose) {
            std::cerr << "No surface formats found\n";
        }
        return false;
    }

    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    if (!checkVk(
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                physicalDevice, surface, &formatCount, formats.data()),
            "Read surface formats")) {
        return false;
            }
    formats.resize(formatCount);

    const auto selected = std::find_if(
        formats.begin(), formats.end(),
        [](const VkSurfaceFormatKHR& option) {
            return option.format == VK_FORMAT_R8G8B8A8_SRGB
                || option.format == VK_FORMAT_B8G8R8A8_SRGB
                || option.format == VK_FORMAT_R8G8B8A8_UNORM
                || option.format == VK_FORMAT_B8G8R8A8_UNORM;
        }
    );

    if (selected == formats.end()) {
        if (verbose) {
            std::cerr << "No RGBA8 or BGRA8 surface format found\n";
        }
        return false;
    }

    const VkSurfaceFormatKHR surfaceFormat = *selected;
    if (verbose) {
        std::cout << "Selected format: " << surfaceFormat.format << '\n';
    }

    // size of image

    swapchainExtent = caps.currentExtent;

    if (swapchainExtent.width == std::numeric_limits<std::uint32_t>::max()) {
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);

        if (width <= 0 || height <= 0) {
            if (verbose) {
                std::cerr << "Window framebuffer has no size\n";
            }
            return false;
        }

        swapchainExtent.width = std::clamp(
            static_cast<std::uint32_t>(width),
            caps.minImageExtent.width, caps.maxImageExtent.width
        );
        swapchainExtent.height = std::clamp(
            static_cast<std::uint32_t>(height),
            caps.minImageExtent.height, caps.maxImageExtent.height
        );
    }

    if (swapchainExtent.width == 0 || swapchainExtent.height == 0) {
        if (verbose) {
            std::cerr << "Swapchain extent has no size\n";
        }
        return false;
    }

    // rise swap len

    std::uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount != 0) {
        imageCount = std::min(imageCount, caps.maxImageCount);
    }

    // alfa chanel

    if ((caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) == 0) {
        if (verbose) {
            std::cerr << "Surface does not support opaque composition\n";
        }
        return false;
    }

    // info and swap create

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = surface;
    info.minImageCount = imageCount;
    info.imageFormat = surfaceFormat.format;
    info.imageColorSpace = surfaceFormat.colorSpace;
    info.imageExtent = swapchainExtent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;

    if (!checkVk(
            vkCreateSwapchainKHR(device, &info, nullptr, &swapchain),
            "vkCreateSwapchainKHR")) {
        return false;
            }

    // get real swap len

    std::uint32_t actualCount = 0;

    if (!checkVk(
            vkGetSwapchainImagesKHR(device, swapchain, &actualCount, nullptr),
            "Count swapchain images")) {
        return false;
            }

    // fill vector by swap

    swapchainImages.resize(actualCount);
    if (!checkVk(
            vkGetSwapchainImagesKHR(
                device, swapchain, &actualCount, swapchainImages.data()),
            "Read swapchain images")) {
        return false;
            }
    swapchainImages.resize(actualCount);
    swapchainFormat = surfaceFormat.format;

    //----------------------------------------------------

    if (verbose) {
        std::cout << "Swapchain: "
                  << swapchainExtent.width << 'x' << swapchainExtent.height
                  << ", images: " << swapchainImages.size() << '\n';
    }

    return true;
}

bool VulkanPresenter::createFrameResources() {

    //create pool

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = queueFamilyIndex;

    if (!checkVk(
            vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool),
            "vkCreateCommandPool")) {
        return false;
            }

    // allocate
    VkCommandBufferAllocateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    bufferInfo.commandPool = commandPool;
    bufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    bufferInfo.commandBufferCount = 1;

    if (!checkVk(
            vkAllocateCommandBuffers(device, &bufferInfo, &commandBuffer),
            "vkAllocateCommandBuffers")) {
        return false;
            }

    // create fence

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

    return checkVk(
        vkCreateFence(device, &fenceInfo, nullptr, &frameFence),
        "vkCreateFence"
    );

}

bool VulkanPresenter::present(const Canvas& canvas) const {

    // get pixels
    if (mappedPixels == nullptr
    || canvas.getWidth() != static_cast<int>(swapchainExtent.width)
    || canvas.getHeight() != static_cast<int>(swapchainExtent.height)) {
        if (verbose) {
            std::cerr << "Pixel buffer is unavailable or Canvas size does not match\n";
        }
        return false;
    }

    static_assert(sizeof(PixelColor) == 4);

    const std::span<const PixelColor> pixels = canvas.pixelsView();

    if (swapchainFormat == VK_FORMAT_B8G8R8A8_SRGB || swapchainFormat == VK_FORMAT_B8G8R8A8_UNORM) {
        unsigned char* destination = static_cast<unsigned char*>(mappedPixels);

        for (const PixelColor& pixel : pixels) {
            destination[0] = pixel.b;
            destination[1] = pixel.g;
            destination[2] = pixel.r;
            destination[3] = pixel.a;
            destination += sizeof(PixelColor);
        }
    } else {
        std::memcpy(mappedPixels, pixels.data(), pixels.size_bytes());
    }

    std::uint32_t imageIndex = 0;

    // get swap image index
    const VkResult result = vkAcquireNextImageKHR(
        device, swapchain, UINT64_MAX,
        VK_NULL_HANDLE, frameFence, &imageIndex
    );

    if (result != VK_SUBOPTIMAL_KHR
        && !checkVk(result, "vkAcquireNextImageKHR")) {
        return false;
        }

    // wait queue
    if (!checkVk(
            vkWaitForFences(device, 1, &frameFence, VK_TRUE, UINT64_MAX),
            "Wait for swapchain image")) {
        return false;
            }

    if (verbose) {
        std::cout << "Acquired image: " << imageIndex << '\n';
    }


    //write commands
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    if (!checkVk(
            vkBeginCommandBuffer(commandBuffer, &beginInfo),
            "vkBeginCommandBuffer")) {
        return false;
            }


    // make image
    VkImageSubresourceRange range{};
    range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    range.levelCount = 1;
    range.layerCount = 1;

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = swapchainImages[imageIndex];
    barrier.subresourceRange = range;

    vkCmdPipelineBarrier(
        commandBuffer,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0, 0, nullptr, 0, nullptr, 1, &barrier
    );


    // fill image
    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent = {swapchainExtent.width, swapchainExtent.height, 1};

    vkCmdCopyBufferToImage(
        commandBuffer,
        stagingBuffer,
        swapchainImages[imageIndex],
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &region
    );


    // prepare for show

    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = 0;

    vkCmdPipelineBarrier(
        commandBuffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        0, 0, nullptr, 0, nullptr, 1, &barrier
    );

    if (!checkVk(vkEndCommandBuffer(commandBuffer), "vkEndCommandBuffer")) {
        return false;
    }

    // move on gpu
    if (!checkVk(vkResetFences(device, 1, &frameFence), "Reset frame fence")) {
        return false;
    }

    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commandBuffer;

    if (!checkVk(vkQueueSubmit(queue, 1, &submit, frameFence), "vkQueueSubmit")) {
        return false;
    }

    if (!checkVk(vkWaitForFences(device, 1, &frameFence, VK_TRUE, UINT64_MAX), "Wait for blue frame")) {
        return false;
    }

    // show image
    VkPresentInfoKHR present{};
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain;
    present.pImageIndices = &imageIndex;


    const VkResult presentResult = vkQueuePresentKHR(queue, &present);

    if (presentResult != VK_SUBOPTIMAL_KHR
        && !checkVk(presentResult, "vkQueuePresentKHR")) {
        return false;
        }

    return true;
}

bool VulkanPresenter::pixelUploadBuffer() {

    //create buffer
    const VkDeviceSize byteCount = static_cast<VkDeviceSize>(swapchainExtent.width) * swapchainExtent.height * 4;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = byteCount;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (!checkVk(
            vkCreateBuffer(device, &bufferInfo, nullptr, &stagingBuffer),
            "vkCreateBuffer")) {
        return false;
            }

    // choose mem type
    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device, stagingBuffer, &requirements);

    VkPhysicalDeviceMemoryProperties memoryProperties{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);

    const VkMemoryPropertyFlags requiredFlags =
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
        | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    std::uint32_t memoryTypeIndex = memoryProperties.memoryTypeCount;

    for (std::uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i) {
        const bool compatible = (requirements.memoryTypeBits & (1u << i)) != 0;
        const auto flags = memoryProperties.memoryTypes[i].propertyFlags;

        if (compatible && (flags & requiredFlags) == requiredFlags) {
            memoryTypeIndex = i;
            break;
        }
    }

    if (memoryTypeIndex == memoryProperties.memoryTypeCount) {
        if (verbose) {
            std::cerr << "No compatible host-visible coherent memory\n";
        }
        return false;
    }


    // allocate mem
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = memoryTypeIndex;

    if (!checkVk(
            vkAllocateMemory(device, &allocation, nullptr, &stagingMemory),
            "vkAllocateMemory")) {
        return false;
            }

    if (!checkVk(
            vkBindBufferMemory(device, stagingBuffer, stagingMemory, 0),
            "vkBindBufferMemory")) {
        return false;
            }

    return checkVk(
        vkMapMemory(device, stagingMemory, 0, byteCount, 0, &mappedPixels),
        "vkMapMemory"
    );
}
