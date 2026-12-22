#include "MadTasks.h"
#include <wx/app.h>
#include <algorithm>

struct MadRequest::State
{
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
    if (auto state = m_State.lock()) state->cancelled = true;
    m_State.reset();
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

MadTaskStatus MadTaskQueue::Submit(MadRequest &request, size_t bytes,
                                   std::function<MadTaskStatus(const MadTask &)> work,
                                   std::function<void(MadTaskStatus)> done,
                                   std::function<void(size_t)> progress)
{
    request.Cancel();
    if (m_Stopping) return MadTaskStatus::Cancelled;
    if (bytes > m_Bytes) return MadTaskStatus::Limit;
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

    wxMutexLocker lock(m_Mutex);
    for (auto it = m_Waiting.begin(); it != m_Waiting.end();)
    {
        if (!(*it)->cancelled) { ++it; continue; }
        m_Live.erase(std::find(m_Live.begin(), m_Live.end(), *it));
        it = m_Waiting.erase(it);
    }
    if (m_Live.size() >= m_Limit) return MadTaskStatus::Limit;
    size_t available = m_Bytes;
    for (const auto &job : m_Live) available -= job->bytes;
    if (bytes > available) return MadTaskStatus::Limit;

    auto state = std::make_shared<State>();
    state->id = ++m_Next;
    state->bytes = bytes;
    state->work = std::move(work);
    state->done = std::move(done);
    state->progress = std::move(progress);
    request.m_State = state;
    m_Live.push_back(state);
    m_Waiting.push_back(state);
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
