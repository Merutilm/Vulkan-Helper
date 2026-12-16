//
// Created by Merutilm on 2025-07-14.
//

#include <vulkan-helper/engine/graphics/Framebuffer.hpp>

#include "vulkan-helper/util/Constants.hpp"

namespace merutilm::vkh {
    Framebuffer::Framebuffer(Core &core, RenderPass &renderPass, const VkExtent2D extent) :
        CoreHandler(core), renderPass(renderPass), extent(extent) {
        Framebuffer::init();
    }

    Framebuffer::~Framebuffer() { Framebuffer::cleanup(); }

    void Framebuffer::init() {
        const auto [width, height] = extent;
        auto &attachments = renderPass.getAttachments();

        size_t count = Constants::MAX_FRAMES_IN_FLIGHT;
        if (!attachments.empty()) {
            count = SIZE_MAX;
            for (const auto &a: attachments) {
                count = std::min(count, a->imageContext.size());
            }
        }
        framebuffer.resize(count);

        for (size_t i = 0; i < framebuffer.size(); ++i) {
            auto attachmentWriteImageViews = std::vector<VkImageView>(attachments.size());
            std::ranges::transform(
                    attachments, attachmentWriteImageViews.begin(),
                    [i](const std::unique_ptr<RenderPassAttachment> &v) { return v->imageContext[i].imageView; });


            const VkFramebufferCreateInfo createInfo = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                                                        .pNext = nullptr,
                                                        .flags = 0,
                                                        .renderPass = renderPass.getRenderPassHandle(),
                                                        .attachmentCount =
                                                                static_cast<uint32_t>(attachmentWriteImageViews.size()),
                                                        .pAttachments = attachmentWriteImageViews.data(),
                                                        .width = width,
                                                        .height = height,
                                                        .layers = 1};


            if (vkCreateFramebuffer(core.getLogicalDevice().getLogicalDeviceHandle(), &createInfo, nullptr,
                                    &framebuffer[i]) != VK_SUCCESS) {
                throw exception_init("Failed to create framebuffer");
            }
        }
    }

    void Framebuffer::cleanup() {
        const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
        for (const VkFramebuffer f: framebuffer) {
            vkDestroyFramebuffer(device, f, nullptr);
        }
    }


} // namespace merutilm::vkh
