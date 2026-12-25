#include "MadTasks.h"
#include <wx/app.h>
#include <algorithm>

struct MadRequest::State
{
    MadTaskQueue *owner;
    MadTaskPriority priority;
    uint64_t id;
    size_t bytes;
    std::atomic<bool> cancelled{false}, posted{false};
    std::atomic<size_t> count{0};
    std::function<MadTaskStatus(const MadTask &)> work;
    std::function<void(MadTaskStatus)> done;
    std::function<void(size_t)> progress;
};

void MadRequest::Cancel()
{
    auto state = m_State.lock();
    m_State.reset();
    if (state && !state->cancelled.exchange(true)) state->owner->DropWaiting(state);
}

uint64_t MadRequest::Id() const
{
    auto state = m_State.lock();
    return state && !state->cancelled ? state->id : 0;
}

bool MadRequest::Pending() const { return Id() != 0; }
bool MadTask::Cancelled() const { return m_State->cancelled; }

void MadTask::Progress(size_t count) const
{
    if (!m_State->progress || Cancelled()) return;
    m_State->count = count;
    if (!m_State->posted.exchange(true))
        m_Queue.CallAfter([state = m_State] {
            state->posted = false;
            if (!state->cancelled) state->progress(state->count);
        });
}

class MadTaskQueue::Worker final : public wxThread
{
    MadTaskQueue &m_Owner;
    ExitCode Entry() override { m_Owner.Run(); return nullptr; }
public:
    explicit Worker(MadTaskQueue &owner) : wxThread(wxTHREAD_JOINABLE), m_Owner(owner) {}
};

MadTaskQueue::MadTaskQueue(size_t concurrency, size_t limit, size_t bytes)
    : m_Concurrency(std::min(concurrency, limit)), m_Limit(limit), m_Bytes(bytes)
{
}

MadTaskQueue::~MadTaskQueue() { Shutdown(); }

void MadTaskQueue::DropWaiting(const std::shared_ptr<State> &state)
{
    wxMutexLocker lock(m_Mutex);
    auto it = std::find(m_Waiting.begin(), m_Waiting.end(), state);
    if (it == m_Waiting.end()) return; // Running jobs keep their reservation until delivery.
    m_Waiting.erase(it);
    m_Live.erase(std::find(m_Live.begin(), m_Live.end(), state));
}

MadTaskStatus MadTaskQueue::Submit(MadRequest &request, size_t bytes,
                                   std::function<MadTaskStatus(const MadTask &)> work,
                                   std::function<void(MadTaskStatus)> done,
                                   std::function<void(size_t)> progress,
                                   MadTaskPriority priority)
{
    request.Cancel();
    if (m_Stopping) return MadTaskStatus::Cancelled;
    if (m_Live.size() >= m_Limit || bytes > m_Bytes) return MadTaskStatus::Limit;
    size_t available = m_Bytes, background = 0, reserved = 0;
    for (const auto &job : m_Live)
    {
        available -= job->bytes;
        if (job->priority == MadTaskPriority::Background)
        {
            ++background;
            reserved += job->bytes;
        }
    }
    if (bytes > available) return MadTaskStatus::Limit;
    // Keep one slot and one eighth of the budget available for user requests.
    if (priority == MadTaskPriority::Background &&
        ((m_Limit > 1 && background + 1 >= m_Limit) ||
         reserved + bytes > m_Bytes - m_Bytes / 8)) return MadTaskStatus::Limit;
    if (m_Workers.empty())
    {
        for (size_t i = 0; i < m_Concurrency; ++i)
        {
            auto worker = std::make_unique<Worker>(*this);
            if (worker->Create() != wxTHREAD_NO_ERROR || worker->Run() != wxTHREAD_NO_ERROR)
                break;
            m_Workers.push_back(std::move(worker));
        }
        if (m_Workers.empty()) return MadTaskStatus::Failed;
    }

    auto state = std::make_shared<State>();
    state->owner = this;
    state->priority = priority;
    state->id = ++m_Next;
    state->bytes = bytes;
    state->work = std::move(work);
    state->done = std::move(done);
    state->progress = std::move(progress);
    request.m_State = state;
    m_Live.push_back(state);
    wxMutexLocker lock(m_Mutex);
    const auto next = std::find_if(m_Waiting.begin(), m_Waiting.end(),
        [priority](const auto &job) { return job->priority < priority; });
    m_Waiting.insert(next, state);
    m_Ready.Signal();
    return MadTaskStatus::Ok;
}

void MadTaskQueue::Run()
{
    for (;;)
    {
        std::shared_ptr<State> state;
        {
            wxMutexLocker lock(m_Mutex);
            while (!m_Stopping && m_Waiting.empty()) m_Ready.Wait();
            if (m_Stopping) return;
            state = m_Waiting.front();
            m_Waiting.pop_front();
        }
        auto status = MadTaskStatus::Cancelled;
        try
        {
            if (!state->cancelled) status = state->work(MadTask(*this, state));
        }
        catch (const std::bad_alloc &) { status = MadTaskStatus::Limit; }
        catch (...) { status = MadTaskStatus::Failed; }
        CallAfter([this, state = std::move(state), status] {
            m_Live.erase(std::find(m_Live.begin(), m_Live.end(), state));
            if (!state->cancelled.exchange(true)) state->done(status);
        });
    }
}

void MadTaskQueue::Shutdown()
{
    {
        wxMutexLocker lock(m_Mutex);
        if (m_Stopping) return;
        m_Stopping = true;
        for (auto &state : m_Live) state->cancelled = true;
        m_Waiting.clear();
        m_Ready.Broadcast();
    }
    for (auto &worker : m_Workers) worker->Wait();
    m_Workers.clear();
    if (wxTheApp) wxTheApp->RemovePendingEventHandler(this);
    DeletePendingEvents();
    m_Live.clear();
}
