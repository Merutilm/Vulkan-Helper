//
// Created by Claude Opus 5.6 on 2026-12-26.
//

#pragma once
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <thread>
#include <vector>

namespace merutilm::vkh {

    /**
     * Runs the pipeline creations on worker threads: the driver compiles the shaders in vkCreate*Pipelines, which takes
     * seconds to minutes without its disk cache. It knows nothing about Vulkan, the tasks do.
     */
    class PipelineCompiler final {
        std::vector<std::thread> workers = {}; // started by the first task
        std::deque<std::packaged_task<void()>> tasks = {}; // not started yet
        mutable std::mutex mutex;
        std::condition_variable changed;
        uint32_t submitted = 0;
        uint32_t finished = 0;
        bool stopping = false;

    public:
        static constexpr uint32_t MAX_WORKERS = 8;

        struct Progress {
            uint32_t finished = 0;
            uint32_t submitted = 0;
        };

        explicit PipelineCompiler() = default;

        ~PipelineCompiler();

        PipelineCompiler(const PipelineCompiler &) = delete;

        PipelineCompiler &operator=(const PipelineCompiler &) = delete;

        PipelineCompiler(PipelineCompiler &&) = delete;

        PipelineCompiler &operator=(PipelineCompiler &&) = delete;

        /** Queues the task and returns at once; the future holds what the task throws. */
        [[nodiscard]] std::shared_future<void> submit(std::function<void()> &&task);

        /** Tasks since the start; both counts are equal when nothing is left to do. */
        [[nodiscard]] Progress getProgress() const;

        /** Blocks until every task is done. */
        void waitIdle();

        /** Drops the tasks that have not started: their futures hold a broken promise. For closing the program. */
        void cancelPending();

    private:
        void workerLoop();
    };
} // namespace merutilm::vkh
