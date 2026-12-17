#pragma once

#include "dopch.h"

#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <future>

namespace dodoe {

    class GfxContext;

    using RenderFrameTask = std::packaged_task<void()>;

    class RenderThread {
        static constexpr Size_t kMaxFramesInFlight = 2;
        std::function<void()> m_shutdown_task{};
        std::thread m_thread{};
        std::deque<RenderFrameTask> m_frames{};
        Size_t m_in_flight_frames{0};
        Bool m_running{false};
        Bool m_spawn_thread{false};
        std::mutex m_mutex{};
        std::condition_variable m_cv{};

    public:
        explicit RenderThread(std::function<void()> shutdown_task = {});
        ~RenderThread();

        RenderThread(const RenderThread&) = delete;
        RenderThread& operator=(const RenderThread&) = delete;

        void start(Bool spawn_thread);
        void stop();
        [[nodiscard]] Bool submitFrame(RenderFrameTask task);
        void waitIdle();

    private:
        void loop();
    };

} // namespace dodoe
