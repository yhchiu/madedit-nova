#ifndef MAD_TASKS_H
#define MAD_TASKS_H

#include <wx/event.h>
#include <wx/thread.h>
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <vector>

enum class MadTaskPriority { Background, Normal, Interactive };
enum class MadTaskStatus { Ok, Cancelled, Limit, Failed };

class MadTaskQueue;

// One request per receiver and operation. Replacing it also invalidates
// callbacks already waiting in the event loop. Own it on the UI thread.
class MadRequest
{
    struct State;
    std::weak_ptr<State> m_State;
    friend class MadTaskQueue;
    friend class MadTask;
public:
    MadRequest() = default;
    MadRequest(const MadRequest &) = delete;
    MadRequest &operator=(const MadRequest &) = delete;
    ~MadRequest() { Cancel(); }
    void Cancel();
    bool Pending() const;
    uint64_t Id() const;
};

class MadTask
{
    MadTaskQueue &m_Queue;
    std::shared_ptr<MadRequest::State> m_State;
    friend class MadTaskQueue;
    MadTask(MadTaskQueue &queue, std::shared_ptr<MadRequest::State> state)
        : m_Queue(queue), m_State(std::move(state)) {}
public:
    bool Cancelled() const;
    void Progress(size_t count) const;
};

// Submit and destroy on the UI thread. Work owns detached input, respects
// its declared byte budget and polls Cancelled(). Only progress and done
// may access the receiver. Outstanding results retain their reservation.
class MadTaskQueue : private wxEvtHandler
{
    using State = MadRequest::State;
    class Worker;
    friend class MadTask;
    friend class MadRequest;
    void DropWaiting(const std::shared_ptr<State> &state);
    wxMutex m_Mutex;
    wxCondition m_Ready{m_Mutex};
    std::deque<std::shared_ptr<State>> m_Waiting;
    std::vector<std::shared_ptr<State>> m_Live;
    std::vector<std::unique_ptr<Worker>> m_Workers;
    const size_t m_Concurrency, m_Limit, m_Bytes;
    uint64_t m_Next = 0;
    bool m_Stopping = false;
    void Run();
public:
    explicit MadTaskQueue(size_t concurrency = 2, size_t limit = 8,
                          size_t bytes = 128 * 1024 * 1024);
    ~MadTaskQueue() override;
    MadTaskStatus Submit(MadRequest &request, size_t bytes,
                         std::function<MadTaskStatus(const MadTask &)> work,
                         std::function<void(MadTaskStatus)> done,
                         std::function<void(size_t)> progress = {},
                         MadTaskPriority priority = MadTaskPriority::Normal);
    void Shutdown();
};
#endif
