//
// Created by Merutilm on 2025-07-09.
//

#include <vulkan-helper/engine/cmd/CommandBufferGroup.hpp>

#include <vulkan-helper/base/vkh_base.hpp>

#include "vulkan-helper/util/Constants.hpp"

namespace merutilm::vkh {
    CommandBufferGroup::CommandBufferGroup(Core &core, CommandPool &commandPool) :
        CoreHandler(core), commandPool(commandPool) {
        CommandBufferGroup::init();
    }

    CommandBufferGroup::~CommandBufferGroup() { CommandBufferGroup::cleanup(); }

    void CommandBufferGroup::init() {
        commandBuffers.resize(Constants::MAX_FRAMES_IN_FLIGHT);
        for (auto &cb: commandBuffers) {
            cb = std::make_unique<CommandBuffer>(core, commandPool);
        }
    }

    void CommandBufferGroup::cleanup() {
        commandBuffers.clear();
    }


} // namespace merutilm::vkh
