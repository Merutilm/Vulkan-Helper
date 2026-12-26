//
// Created by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/core/PipelineCompiler.hpp>

#include <algorithm>

namespace merutilm::vkh {

    PipelineCompiler::~PipelineCompiler() {
        cancelPending();
        {
            std::scoped_lock lock(mutex);
            stopping = true;
        }
        changed.notify_all();
        for (std::thread &worker: workers) worker.join();
    }

    std::shared_future<void> PipelineCompiler::submit(std::function<void()> &&task) {
        std::packaged_task<void()> packaged(std::move(task));
        std::shared_future<void> result = packaged.get_future().share();
        {
            std::scoped_lock lock(mutex);
            if (workers.empty()) {
                // one thread is left to the caller, which goes on loading
                const uint32_t hardware = std::max(std::thread::hardware_concurrency(), 2u);
                const uint32_t count = std::min(hardware - 1, MAX_WORKERS);
                for (uint32_t i = 0; i < count; ++i) workers.emplace_back([this] { workerLoop(); });
            }
            tasks.push_back(std::move(packaged));
            ++submitted;
        }
        changed.notify_all();
        return result;
    }

    PipelineCompiler::Progress PipelineCompiler::getProgress() const {
        std::scoped_lock lock(mutex);
        return {.finished = finished, .submitted = submitted};
    }

    void PipelineCompiler::waitIdle() {
        std::unique_lock lock(mutex);
        changed.wait(lock, [this] { return finished == submitted; });
    }

    void PipelineCompiler::cancelPending() {
        std::deque<std::packaged_task<void()>> dropped;
        {
            std::scoped_lock lock(mutex);
            dropped.swap(tasks);
            submitted -= static_cast<uint32_t>(dropped.size());
        }
        changed.notify_all();
    }

    void PipelineCompiler::workerLoop() {
        std::unique_lock lock(mutex);
        while (true) {
            changed.wait(lock, [this] { return stopping || !tasks.empty(); });
            if (tasks.empty()) return; // stopping
            {
                std::packaged_task<void()> task = std::move(tasks.front());
                tasks.pop_front();
                lock.unlock();
                task();
            }
            lock.lock();
            ++finished;
            changed.notify_all();
        }
    }
} // namespace merutilm::vkh
