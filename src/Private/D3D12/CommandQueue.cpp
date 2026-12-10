#include "D3D12/CommandQueue.h"

#include "D3D12/CommandList.h"

#include <exception>
#include <tuple>

namespace stf
{
    CommandQueue::CommandQueue(ObjectToken InToken, CreationParams InParams)
        : Object(InToken)
        , m_Queue(std::move(InParams.Queue))
        , m_Fence(std::move(InParams.Fence))
    {
    }

    CommandQueue::~CommandQueue()
    {
        std::ignore = TryFlushQueue().or_else(
            [](const Error& InError) -> ExpectedError<void>
            {
                if (Errors::Fence::IsDeviceRemoved(InError))
                {
                    return {};
                }

                // It isn't safe to release a queue that may still have work in flight.
                std::terminate();
            });
    }

    bool CommandQueue::HasFencePointBeenReached(const Fence::FencePoint& InFencePoint) const
    {
        return ThrowIfError(m_Fence->HasCompleted(InFencePoint));
    }

    Fence::FencePoint CommandQueue::Signal()
    {
        return ThrowIfError(m_Fence->Signal(*m_Queue.Get()));
    }

    Fence::FencePoint CommandQueue::NextSignal()
    {
        return m_Fence->NextSignal();
    }

    ExpectedError<void> CommandQueue::WaitOnFenceCPU(const Fence::FencePoint& InFencePoint)
    {
        return m_Fence->WaitCPU(InFencePoint);
    }

    ExpectedError<void> CommandQueue::WaitOnFenceCPU(const Fence::FencePoint& InFencePoint, const Milliseconds<u32> InTimeout)
    {
        return m_Fence->WaitCPU(InFencePoint, InTimeout);
    }

    void CommandQueue::WaitOnFenceGPU(const Fence::FencePoint& InFencePoint)
    {
        ThrowIfError(m_Fence->WaitOnQueue(*m_Queue.Get(), InFencePoint));
    }

    void CommandQueue::SyncWithQueue(CommandQueue& InQueue)
    {
        WaitOnFenceGPU(InQueue.Signal());
    }

    void CommandQueue::FlushQueue()
    {
        ThrowIfError(TryFlushQueue());
    }

    ExpectedError<void> CommandQueue::TryFlushQueue()
    {
        return m_Fence->Signal(*m_Queue.Get())
            .and_then(
                [this](const Fence::FencePoint& InPoint)
                {
                    return WaitOnFenceCPU(InPoint);
                });
    }

    void CommandQueue::ExecuteCommandList(CommandList& InList)
    {
        InList.Close();
        ID3D12CommandList* rawList = InList.GetRaw();
        m_Queue->ExecuteCommandLists(1, &rawList);
    }

    ID3D12CommandQueue* CommandQueue::GetRaw() const
    {
        return m_Queue.Get();
    }

    CommandQueue::operator ID3D12CommandQueue* () const
    {
        return GetRaw();
    }

    const Fence& CommandQueue::GetFence() const
    {
        return *m_Fence;
    }

    D3D12_COMMAND_LIST_TYPE CommandQueue::GetType() const
    {
        return m_Queue->GetDesc().Type;
    }
}
