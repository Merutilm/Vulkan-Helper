//
// Created by Merutilm on 2025-07-14.
//

#include <vulkan-helper/engine/sync/SyncObjectGroup.hpp>

#include "vulkan-helper/util/Constants.hpp"

namespace merutilm::vkh {
    SyncObjectGroup::SyncObjectGroup(Core & core) : CoreHandler(core) {
        SyncObjectGroup::init();
    }

    SyncObjectGroup::~SyncObjectGroup() {
        SyncObjectGroup::cleanup();
    }

    void SyncObjectGroup::init() {
        fences.reserve(Constants::MAX_FRAMES_IN_FLIGHT);
        waitSemaphores.reserve(Constants::MAX_FRAMES_IN_FLIGHT);
        signalSemaphores.reserve(Constants::MAX_FRAMES_IN_FLIGHT);
        for (uint32_t i = 0; i < Constants::MAX_FRAMES_IN_FLIGHT; ++i) {
            fences.emplace_back(std::make_unique<Fence>(core));
            waitSemaphores.emplace_back(std::make_unique<Semaphore>(core));
            signalSemaphores.emplace_back(std::make_unique<Semaphore>(core));
        }
    }

    void SyncObjectGroup::cleanup() {
        signalSemaphores.clear();
        waitSemaphores.clear();
        fences.clear();
    }
}
