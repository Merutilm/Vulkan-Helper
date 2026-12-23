//
// Created by Merutilm on 2025-08-29.
//

#pragma once

namespace merutilm::vkh::config {
// VKH_FORCE_VALIDATION: validation layer + debug messenger in optimized builds too
#if defined(NDEBUG) && !defined(VKH_FORCE_VALIDATION)
    static constexpr bool ENABLE_VALIDATION = false;
#else
    static constexpr bool ENABLE_VALIDATION = true;
#endif
    static constexpr float INITIAL_FPS = 60.0f;
}
