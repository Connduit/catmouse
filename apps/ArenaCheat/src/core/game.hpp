#pragma once

#include "core/ProcessManager.hpp"
#include "core/memory/memory_read_result.hpp"

namespace arena
{
class Memory;
}

namespace arena::cheat
{

class Game
{
public:
    explicit Game(Memory& memory);
    void refresh(const TargetProcess& process);

    const TargetProcess& process() const
    {
        return process_;
    }
    const MemoryReadResult& observation() const
    {
        return observation_;
    }
    bool detected() const
    {
        return process_.status == TargetStatus::detected;
    }
    bool live() const
    {
        return observation_.freshnessAt() == ObservationFreshness::valid;
    }
    bool canWrite() const;

private:
    Memory& memory_;
    TargetProcess process_;
    MemoryReadResult observation_;
};

} // namespace arena::cheat
