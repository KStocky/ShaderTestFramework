#pragma once
#include "Platform.h"

#include "Utility/Error.h"
#include "Utility/Object.h"
#include "Utility/Pointer.h"
#include "Utility/Time.h"
#include <d3d12.h>

namespace stf
{
    namespace Errors::Fence
    {
        ErrorFragment DeviceRemoved();
        ErrorFragment WaitTimedOut();
        bool IsDeviceRemoved(const Error& InError);
    }

    class Fence 
        : public Object
    {
    public:

        struct FencePoint
        {
            friend class Fence;
            FencePoint() = default;
        private:

            FencePoint(ID3D12Fence1* InFence, const u64 InValue)
                : Fence(InFence)
                , SignalledValue(InValue)
            {
            }

            ID3D12Fence1* Fence = nullptr;
            u64 SignalledValue = 0;
        };

        struct CreationParams
        {
            ComPtr<ID3D12Fence1> Fence = nullptr;
            u64 InitialValue = 0;
        };

        Fence(ObjectToken, CreationParams InParams);

        [[nodiscard]] ExpectedError<FencePoint> Signal(ID3D12CommandQueue& InQueue);
        [[nodiscard]] FencePoint NextSignal();
        ExpectedError<void> WaitCPU(const FencePoint& InFencePoint) const;
        ExpectedError<void> WaitCPU(const FencePoint& InFencePoint, const Milliseconds<u32> InTimeOut) const;
        ExpectedError<void> WaitOnQueue(ID3D12CommandQueue& InQueue, const FencePoint& InFencePoint) const;
        ExpectedError<bool> HasCompleted(const FencePoint& InFencePoint) const;

        ID3D12Fence* GetRaw() const;
        operator ID3D12Fence* () const;

    private:

        ExpectedError<void> Validate(const FencePoint& InFencePoint) const;
        ExpectedError<u64> GetCompletedValue() const;

        ExpectedError<void> WaitForFencePoint(const FencePoint& InFencePoint, DWORD InTimeout) const;

        ComPtr<ID3D12Fence1> m_Fence = nullptr;
        u64 m_NextValue = 0;
    };
}