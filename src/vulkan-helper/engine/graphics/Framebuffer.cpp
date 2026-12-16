//
// Created by Merutilm on 2025-07-14.
//

#include <vulkan-helper/engine/graphics/Framebuffer.hpp>

namespace merutilm::vkh {
    Framebuffer::Framebuffer(Core & core, const Swapchain &swapchain, RenderPass & renderPass,
                             const VkExtent2D extent) : CoreHandler(core), swapchain(swapchain), renderPass(renderPass), extent(extent) {
        Framebuffer::init();
    }

    Framebuffer::~Framebuffer() {
        Framebuffer::cleanup();
    }

    void Framebuffer::init() {
        const auto [width, height] = extent;
        framebuffer.resize(swapchain.imageCount());
        auto & attachments = renderPass.getAttachments();

        for (uint32_t i = 0; i < swapchain.imageCount(); ++i) {
            auto attachmentWriteImageViews = std::vector<VkImageView>(attachments.size());
            std::ranges::transform(attachments, attachmentWriteImageViews.begin(), [i](const std::unique_ptr<RenderPassAttachment> &v) {
                return v->imageContext[i].imageView;
            });



            const VkFramebufferCreateInfo createInfo = {
                .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .renderPass = renderPass.getRenderPassHandle(),
                .attachmentCount = static_cast<uint32_t>(attachmentWriteImageViews.size()),
                .pAttachments = attachmentWriteImageViews.data(),
                .width = width,
                .height = height,
                .layers = 1
            };


            if (vkCreateFramebuffer(core.getLogicalDevice().getLogicalDeviceHandle(), &createInfo, nullptr,
                                    &framebuffer[i]) != VK_SUCCESS) {
                throw exception_init("Failed to create framebuffer");
            }
        }
    }

    void Framebuffer::cleanup() {
        const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
        for (uint32_t i = 0; i < swapchain.imageCount(); ++i) {
            vkDestroyFramebuffer(device, framebuffer[i], nullptr);
        }
    }


}
