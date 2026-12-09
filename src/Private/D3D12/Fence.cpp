#include "D3D12/Fence.h"
#include <limits>

namespace stf
{
    namespace Errors::Fence
    {
        constexpr FixedString DeviceRemovedFormat = "D3D12 device was removed";

        ErrorFragment DeviceRemoved()
        {
            return ErrorFragment::Make<DeviceRemovedFormat>();
        }

        ErrorFragment WaitTimedOut()
        {
            return ErrorFragment::Make<"CPU fence wait timed out">();
        }

        bool IsDeviceRemoved(const Error& InError)
        {
            return InError.HasFragmentWithFormat(StringLiteral{ DeviceRemovedFormat.Data });
        }
    }

    namespace
    {
        Error FenceOperationFailed(const std::string_view InOperation, const HRESULT InResult)
        {
            return Error::FromFragment<"{} failed with HRESULT {:#010x}">(InOperation, static_cast<u32>(InResult));
        }
    }

    Fence::Fence(ObjectToken InToken, CreationParams InParams)
        : Object(InToken)
        , m_Fence(std::move(InParams.Fence))
        , m_NextValue(InParams.InitialValue + 1)
    {
    }

    ExpectedError<Fence::FencePoint> Fence::Signal(ID3D12CommandQueue& InQueue)
    {
        if (const auto hr = InQueue.Signal(m_Fence.Get(), m_NextValue); FAILED(hr))
        {
            auto error = FenceOperationFailed("ID3D12CommandQueue::Signal", hr);
            if (hr == DXGI_ERROR_DEVICE_REMOVED || !GetCompletedValue())
            {
                error += Errors::Fence::DeviceRemoved();
            }
            return Unexpected{ std::move(error) };
        }

        return FencePoint{ m_Fence.Get(), m_NextValue++ };
    }

    Fence::FencePoint Fence::NextSignal()
    {
        return FencePoint{ m_Fence.Get(), m_NextValue };
    }

    ExpectedError<void> Fence::WaitCPU(const FencePoint& InFencePoint) const
    {
        return WaitForFencePoint(InFencePoint, INFINITE);
    }

    ExpectedError<void> Fence::WaitCPU(const FencePoint& InFencePoint, const Milliseconds<u32> InTimeOut) const
    {
        return WaitForFencePoint(InFencePoint, InTimeOut.count());
    }

    ExpectedError<void> Fence::WaitOnQueue(ID3D12CommandQueue& InQueue, const FencePoint& InFencePoint) const
    {
        if (const auto hr = InQueue.Wait(InFencePoint.Fence, InFencePoint.SignalledValue); FAILED(hr))
        {
            auto error = FenceOperationFailed("ID3D12CommandQueue::Wait", hr);
            if (hr == DXGI_ERROR_DEVICE_REMOVED)
            {
                error += Errors::Fence::DeviceRemoved();
            }
            return Unexpected{ std::move(error) };
        }
        return {};
    }

    ExpectedError<bool> Fence::HasCompleted(const FencePoint& InFencePoint) const
    {
        return Validate(InFencePoint)
            .and_then(
                [this]()
                {
                    return GetCompletedValue();
                })
            .transform(
                [&](const u64 InCompletedValue)
                {
                    return InCompletedValue >= InFencePoint.SignalledValue;
                }
            );
    }

    ID3D12Fence* Fence::GetRaw() const
    {
        return m_Fence.Get();
    }

    Fence::operator ID3D12Fence* () const
    {
        return GetRaw();
    }

    ExpectedError<void> Fence::Validate(const FencePoint& InFencePoint) const
    {
        if (m_Fence.Get() != InFencePoint.Fence)
        {
            return Unexpected{ Error::FromFragment<"Fence point belongs to a different fence">() };
        }

        return {};
    }

    ExpectedError<u64> Fence::GetCompletedValue() const
    {
        const auto value = m_Fence->GetCompletedValue();
        if (value == std::numeric_limits<u64>::max())
        {
            return Unexpected{ Error{ Errors::Fence::DeviceRemoved() } };
        }

        return value;
    }

    ExpectedError<void> Fence::WaitForFencePoint(const FencePoint& InFencePoint, const DWORD InTimeout) const
    {
        return HasCompleted(InFencePoint)
            .and_then(
                [&](const bool InCompleted) -> ExpectedError<void>
                {
                    if (InCompleted)
                    {
                        return {};
                    }

                    HRESULT hr;
                    DWORD waitResult = WAIT_OBJECT_0;
                    DWORD waitError = ERROR_SUCCESS;
                    if (InTimeout == INFINITE)
                    {
                        hr = m_Fence->SetEventOnCompletion(InFencePoint.SignalledValue, nullptr);
                    }
                    else
                    {
                        HANDLE event = CreateEventEx(nullptr, nullptr, false, EVENT_ALL_ACCESS);
                        if (!event)
                        {
                            return Unexpected{ Error::FromFragment<"CreateEventEx failed with Win32 error {}">(GetLastError()) };
                        }

                        hr = m_Fence->SetEventOnCompletion(InFencePoint.SignalledValue, event);
                        if (SUCCEEDED(hr))
                        {
                            waitResult = WaitForSingleObject(event, InTimeout);
                            if (waitResult == WAIT_FAILED)
                            {
                                waitError = GetLastError();
                            }
                        }
                        CloseHandle(event);
                    }

                    // Device removal also wakes fence waiters.
                    return GetCompletedValue()
                        .and_then(
                            [hr, waitResult, waitError](u64) -> ExpectedError<void>
                            {
                                if (FAILED(hr))
                                {
                                    auto error = FenceOperationFailed("ID3D12Fence::SetEventOnCompletion", hr);
                                    if (hr == DXGI_ERROR_DEVICE_REMOVED)
                                    {
                                        error += Errors::Fence::DeviceRemoved();
                                    }
                                    return Unexpected{ std::move(error) };
                                }

                                switch (waitResult)
                                {
                                    case WAIT_OBJECT_0:
                                    {
                                        return {};
                                    }
                                    case WAIT_TIMEOUT:
                                    {
                                        return Unexpected{ Error{ Errors::Fence::WaitTimedOut() } };
                                    }
                                    case WAIT_FAILED:
                                    {
                                        return Unexpected{ Error::FromFragment<"WaitForSingleObject failed with Win32 error {}">(waitError) };
                                    }
                                    default:
                                    {
                                        return Unexpected{ Error::FromFragment<"Unexpected fence wait result: {}">(waitResult) };
                                    }
                                }
                            });
                });
    }
}
