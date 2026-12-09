#include <Platform.h>
#include <D3D12/CommandQueue.h>
#include <D3D12/GPUDevice.h>
#include <Utility/EnumReflection.h>

#include <functional>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

class CommandQueueTestFixture
{

protected:

    void BeginTestCase(const stf::GPUDevice::EDeviceType InType) const
    {
        device = stf::Object::New<stf::GPUDevice> (
            stf::GPUDevice::CreationParams
            {
                .DeviceType = InType
            });
    }

    void EndTestCase() const
    {
        device = nullptr;
    }

    mutable stf::SharedPtr<stf::GPUDevice> device;
};

TEST_CASE_PERSISTENT_FIXTURE( CommandQueueTestFixture, "Scenario: CommandQueueTests")
{
    using namespace stf;

    GIVEN("A command queue on a dedicated software device with an unsignalled fence point")
    {
        const auto dedicatedDevice = Object::New<GPUDevice>(GPUDevice::CreationParams{});
        const auto queue = dedicatedDevice->CreateCommandQueue(D3D12_COMMAND_QUEUE_DESC{});
        const auto fencePoint = queue->NextSignal();
        REQUIRE_FALSE(queue->HasFencePointBeenReached(fencePoint));

        WHEN("The device is removed")
        {
            ComPtr<ID3D12Device5> rawDevice;
            REQUIRE(SUCCEEDED(queue->GetRaw()->GetDevice(IID_PPV_ARGS(rawDevice.GetAddressOf()))));
            rawDevice->RemoveDevice();

            const auto deviceRemovedMessage = Catch::Matchers::MessageMatches(
                Catch::Matchers::ContainsSubstring(std::string{ Errors::Fence::DeviceRemoved().Error() }));

            THEN("Polling reports device removal instead of completion")
            {
                const auto completion = queue->GetFence().HasCompleted(fencePoint);
                REQUIRE_FALSE(completion.has_value());
                REQUIRE(completion.error().HasFragment(Errors::Fence::DeviceRemoved()));
                REQUIRE_THROWS_MATCHES(queue->HasFencePointBeenReached(fencePoint), std::runtime_error, deviceRemovedMessage);
            }

            THEN("A timed wait reports device removal")
            {
                const auto wait = queue->WaitOnFenceCPU(fencePoint, Milliseconds<u32>{ 100u });
                REQUIRE_FALSE(wait.has_value());
                REQUIRE(wait.error().HasFragment(Errors::Fence::DeviceRemoved()));
            }

            THEN("An untimed wait reports device removal")
            {
                const auto untimedWait = queue->WaitOnFenceCPU(fencePoint);
                REQUIRE_FALSE(untimedWait.has_value());
                REQUIRE(untimedWait.error().HasFragment(Errors::Fence::DeviceRemoved()));
            }

            THEN("Flushing throws with a device removal message")
            {
                REQUIRE_THROWS_MATCHES(queue->FlushQueue(), std::runtime_error, deviceRemovedMessage);
            }
        }
    }

    const auto deviceType = GENERATE
    (
        GPUDevice::EDeviceType::Hardware, 
        GPUDevice::EDeviceType::Software
    );

    GIVEN("DeviceType: " << Enum::UnscopedName(deviceType))
    {
        SECTION("Setup")
        {
            REQUIRE_FALSE(device);
            BeginTestCase(deviceType);
            REQUIRE(device);
        }

        AND_GIVEN("Two command queues created")
        {
            auto directQueue = device->CreateCommandQueue(
                D3D12_COMMAND_QUEUE_DESC
                {
                    .Type = D3D12_COMMAND_LIST_TYPE_DIRECT,
                    .Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL,
                    .Flags = D3D12_COMMAND_QUEUE_FLAG_NONE,
                    .NodeMask = 0
                }
            );

            auto copyQueue = device->CreateCommandQueue(
                D3D12_COMMAND_QUEUE_DESC
                {
                    .Type = D3D12_COMMAND_LIST_TYPE_COPY,
                    .Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL,
                    .Flags = D3D12_COMMAND_QUEUE_FLAG_NONE,
                    .NodeMask = 0
                }
            );

            THEN("queues are valid")
            {
                REQUIRE(directQueue);
                REQUIRE(copyQueue);
            }

            WHEN("Fence signalled with no work")
            {
                const auto fencePoint = directQueue->Signal();

                THEN("Fence point will have been reached immediately")
                {
                    REQUIRE(directQueue->HasFencePointBeenReached(fencePoint));
                }
            }

            WHEN("Next signalled fence point queried")
            {
                const auto futureFencePoint = copyQueue->NextSignal();

                THEN("Fence point will not have been reached")
                {
                    REQUIRE_FALSE(copyQueue->HasFencePointBeenReached(futureFencePoint));
                }

                THEN("Flushing reaches that fence point")
                {
                    copyQueue->FlushQueue();
                    REQUIRE(copyQueue->HasFencePointBeenReached(futureFencePoint));
                }

                THEN("Waiting for the unsignalled fence point reports a timeout")
                {
                    const auto waitResult = copyQueue->WaitOnFenceCPU(futureFencePoint, Milliseconds<u32>{ 0u });
                    REQUIRE_FALSE(waitResult.has_value());
                    CHECK(waitResult.error().HasFragment(Errors::Fence::WaitTimedOut()));
                }

                AND_WHEN("Future fence point is waited on by another queue")
                {
                    directQueue->WaitOnFenceGPU(futureFencePoint);

                    AND_WHEN("The queue that is waiting is signalled")
                    {
                        const auto waitingFencePoint = directQueue->Signal();

                        THEN("Fence point is not reached")
                        {
                            REQUIRE_FALSE(directQueue->HasFencePointBeenReached(waitingFencePoint));
                        }

                        AND_WHEN("The future fence point is eventually signalled")
                        {
                            [[maybe_unused]] const auto actualFencePoint = copyQueue->Signal();
                            const auto waitResult = directQueue->WaitOnFenceCPU(waitingFencePoint, Milliseconds<u32>{ 1u });

                            THEN("Future fence point has been reached")
                            {
                                REQUIRE(copyQueue->HasFencePointBeenReached(futureFencePoint));
                            }

                            THEN("Waiting queue is no longer waiting")
                            {
                                REQUIRE(waitResult.has_value());
                                REQUIRE(directQueue->HasFencePointBeenReached(waitingFencePoint));
                            }
                        }
                    }
                }
            }

            [[maybe_unused]] const auto directSignal = directQueue->Signal();
            [[maybe_unused]] const auto copySignal = copyQueue->Signal();
        }

        SECTION("Teardown")
        {
            EndTestCase();
        }
    }
}