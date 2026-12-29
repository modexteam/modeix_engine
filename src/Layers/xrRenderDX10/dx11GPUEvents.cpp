#include "../xrRender/Debug/dxGPUEvents.h"
#include <wrl/client.h>
#include <chrono>

using Microsoft::WRL::ComPtr;

namespace
{
struct Event
{
    ComPtr<ID3D11Query> begin, end;
    shared_str name;
    u32 depth = 0;
};

struct Frame
{
    ComPtr<ID3D11Query> disjoint;
    xr_vector<Event> events;
    u32 count = 0;
    double intervalMs = 0;
    u64 sequence = 0; // Nonzero while submitted and not yet resolved.
};

Frame frames[4];
Frame* active = nullptr;
u64 sequence = 0;
using Clock = std::chrono::steady_clock;
Clock::time_point previousBegin{};
u32 depth = 0;
bool unavailable = false;
gpu_events_perf published{}, scratch{};

bool CreateQuery(D3D11_QUERY kind, ComPtr<ID3D11Query>& query)
{
    if (query.Get())
        return true;
    const D3D11_QUERY_DESC desc{kind, 0};
    const HRESULT result = RDevice->CreateQuery(&desc, query.GetAddressOf());
    if (SUCCEEDED(result))
        return true;
    if (!unavailable)
        Msg("! GPU timestamps unavailable: CreateQuery returned 0x%08x", static_cast<unsigned>(result));
    unavailable = true;
    return false;
}

void PollOldest()
{
    Frame* oldest = nullptr;
    for (auto& slot : frames)
        if (slot.sequence && (!oldest || slot.sequence < oldest->sequence))
            oldest = &slot;
    if (!oldest)
        return;

    constexpr UINT flags = D3D11_ASYNC_GETDATA_DONOTFLUSH;
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT timing{};
    const HRESULT status = RContext->GetData(oldest->disjoint.Get(), &timing, sizeof(timing), flags);
    if (status == S_FALSE)
        return;
    if (status == S_OK && !timing.Disjoint && timing.Frequency)
    {
        scratch.count = 0;
        for (u32 i = 0; i < oldest->count; ++i)
        {
            const auto& event = oldest->events[i];
            u64 begin = 0, end = 0;
            const HRESULT beginStatus = RContext->GetData(event.begin.Get(), &begin, sizeof(begin), flags);
            const HRESULT endStatus = RContext->GetData(event.end.Get(), &end, sizeof(end), flags);
            if (FAILED(beginStatus) || FAILED(endStatus))
            {
                oldest->sequence = 0;
                return;
            }
            if (beginStatus != S_OK || endStatus != S_OK)
                return;
            if (end >= begin)
            {
                auto& sample = scratch.events[scratch.count++];
                sample = {timing.Frequency, begin, end, event.depth, event.name};
            }
        }
        // Publish a complete frame, never a partial set of timings.
        for (u64 i = 0; i < scratch.count; ++i)
            published.events[i] = scratch.events[i];
        published.count = scratch.count;
        published.sequence = oldest->sequence;
        published.frame_interval_ms = oldest->intervalMs;
    }
    if (FAILED(status) && !unavailable)
    {
        Msg("! GPU timestamp readback failed: 0x%08x", static_cast<unsigned>(status));
        unavailable = true;
    }
    oldest->sequence = 0;
}
}

void GPUEvents_BeginRendering()
{
    const auto now = Clock::now();
    const double interval = previousBegin == Clock::time_point{} ? 0.0 :
        std::chrono::duration<double, std::milli>(now - previousBegin).count();
    previousBegin = now;
    PollOldest();
    if (active || unavailable)
        return;
    for (auto& slot : frames)
    {
        if (slot.sequence)
            continue;
        if (!CreateQuery(D3D11_QUERY_TIMESTAMP_DISJOINT, slot.disjoint))
            return;
        active = &slot;
        active->count = 0;
        active->intervalMs = interval;
        depth = 0;
        RContext->Begin(active->disjoint.Get());
        GPUEvents_PushEvent("Frame");
        return;
    }
    // All slots are still queued on the GPU; skip this capture, not the frame.
    ++published.skipped;
}

int GPUEvents_PushEvent(const char* name)
{
    if (!active || unavailable || active->count >= QUERY_MAX_COUNT)
        return -1;
    const u32 index = active->count;
    if (index == active->events.size())
        active->events.emplace_back();
    auto& event = active->events[index];
    if (!CreateQuery(D3D11_QUERY_TIMESTAMP, event.begin) ||
        !CreateQuery(D3D11_QUERY_TIMESTAMP, event.end))
        return -1;
    event.name = name;
    event.depth = depth++;
    RContext->End(event.begin.Get());
    ++active->count;
    return static_cast<int>(index);
}

void GPUEvents_PopEvent(int index)
{
    if (!active || index < 0 || static_cast<u32>(index) >= active->count || !depth)
        return;
    RContext->End(active->events[index].end.Get());
    --depth;
}

void GPUEvents_EndRendering()
{
    if (!active)
        return;
    GPUEvents_PopEvent(0);
    RContext->End(active->disjoint.Get());
    active->sequence = active->count ? ++sequence : 0;
    active = nullptr;
    depth = 0;
}

void GPUEvents_Reset()
{
    active = nullptr;
    depth = 0;
    sequence = 0;
    previousBegin = {};
    unavailable = false;
    for (auto& slot : frames)
        slot = Frame{};
    published = {};
    scratch = {};
}

const gpu_events_perf& GPUEvents_Statistics()
{
    return published;
}
