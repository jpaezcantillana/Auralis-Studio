#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace auralis
{
struct MidiEvent
{
    uint8_t status = 0;
    uint8_t data1 = 0;
    uint8_t data2 = 0;
};

// A bounded single-producer/single-consumer queue. MIDI hardware and the UI
// use separate instances, so the real-time callback never needs a mutex.
template <std::size_t Capacity>
class MidiEventQueue
{
public:
    bool push (const MidiEvent& event) noexcept
    {
        const auto write = writeIndex.load (std::memory_order_relaxed);
        const auto next = (write + 1) % Capacity;
        if (next == readIndex.load (std::memory_order_acquire))
            return false;

        events[write] = event;
        writeIndex.store (next, std::memory_order_release);
        return true;
    }

    bool pop (MidiEvent& event) noexcept
    {
        const auto read = readIndex.load (std::memory_order_relaxed);
        if (read == writeIndex.load (std::memory_order_acquire))
            return false;

        event = events[read];
        readIndex.store ((read + 1) % Capacity, std::memory_order_release);
        return true;
    }

private:
    std::array<MidiEvent, Capacity> events {};
    std::atomic<std::size_t> writeIndex { 0 };
    std::atomic<std::size_t> readIndex { 0 };
};
}
