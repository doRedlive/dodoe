// do@Redlive

#include "render_thread.h"
#include "runtime/core/memory/memory.h"
#include "runtime/core/memory/thread_allocator.h"

namespace dodoe {

    RenderThread::RenderThread(std::function<void()> shutdown_task)
        : m_shutdown_task(std::move(shutdown_task)) {
    }

    RenderThread::~RenderThread() {
        stop();
    }

    void RenderThread::start(const Bool spawn_thread) {
        DO_PROFILE_SCOPE_CATEGORY("RenderThread::start", "startup");
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_running) return;
        m_spawn_thread = spawn_thread;
        m_running = true;
        if (spawn_thread) m_thread = std::thread(&RenderThread::loop, this);
        DO_INFO("Started.");
    }

    void RenderThread::stop() {
        DO_PROFILE_SCOPE_CATEGORY("RenderThread::stop", "shutdown");
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (!m_running && !m_thread.joinable()) return;
            m_running = false;
        }
        m_cv.notify_all();
        if (m_thread.joinable()) m_thread.join();
        DO_INFO("Stopped.");
    }

    Bool RenderThread::submitFrame(RenderFrameTask task) {
        DO_PROFILE_SCOPE_CATEGORY("RenderThread::submitFrame", "frame");
        std::unique_lock<std::mutex> lock(m_mutex);
        if (!m_spawn_thread) {
            if (!m_running) return false;
            lock.unlock();
            task();
            return true;
        }
        m_cv.wait(lock, [this] { return !m_running || m_in_flight_frames < kMaxFramesInFlight; });
        if (!m_running) return false;
        m_frames.push_back(std::move(task));
        ++m_in_flight_frames;
        lock.unlock();
        m_cv.notify_all();
        return true;
    }

    void RenderThread::waitIdle() {
        DO_ASSERT(m_thread.get_id() != std::this_thread::get_id(), "RenderThread cannot wait for itself");
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this] { return m_in_flight_frames == 0; });
    }

    void RenderThread::loop() {
        DO_PROFILE_THREAD_NAME("RenderThread");
        Memory::InitThread();
        while (true) {
            RenderFrameTask task;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait(lock, [this] { return !m_frames.empty() || !m_running; });
                if (!m_running && m_frames.empty()) break;
                task = std::move(m_frames.front());
                m_frames.pop_front();
            }

            const UInt64 cur = Memory::CurrentFrameEpoch();
            ThreadAllocator* ta = threadAllocatorPtr();
            if (ta && ta->last_reset_epoch.exchange(cur) != cur) ta->frame.reset();
            {
                DO_PROFILE_SCOPE_CATEGORY("RenderThread::frame", "frame");
                task();
            }
            task = {};
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                --m_in_flight_frames;
            }
            m_cv.notify_all();
        }
        if (m_shutdown_task) m_shutdown_task();
        Memory::ShutdownThread();
    }

} // namespace dodoe
