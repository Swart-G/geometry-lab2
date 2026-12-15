#ifndef GEOMETRY_LAB2_VULKANPRESENTER_HPP
#define GEOMETRY_LAB2_VULKANPRESENTER_HPP

#include <cstdint>
#include <vector>
#include <vulkan/vulkan.h>

class Canvas;

struct GLFWwindow;

class VulkanPresenter {
public:
    void setVerbose(bool enabled) {
        verbose = enabled;
    }

    VulkanPresenter(int width, int height, const char* title);
    virtual ~VulkanPresenter() = default;

    VkExtent2D framebufferExtent() const;

    static void pollEvents();
    bool shouldClose() const;
    bool isKeyDown(int key) const;

    bool present(const Canvas& canvas) const;

private:
    bool verbose = false;

    GLFWwindow* window = nullptr;

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;

    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;

    std::uint32_t queueFamilyIndex = 0;
    VkQueue queue = VK_NULL_HANDLE;

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapchainFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchainExtent{};
    std::vector<VkImage> swapchainImages;

    VkCommandPool commandPool = VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    VkFence frameFence = VK_NULL_HANDLE;

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    void* mappedPixels = nullptr;


    void createInstance();
    void createSurface();
    bool createDevice();
    bool createSwapchain();
    bool createFrameResources();
    bool pixelUploadBuffer();

};

#endif // GEOMETRY_LAB2_VULKANPRESENTER_HPP
