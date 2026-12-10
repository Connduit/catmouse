#include "game.hpp"

#include "core/memory/Memory.hpp"

namespace arena::cheat
{

Game::Game(Memory& memory)
    : memory_(memory)
{
}

void Game::refresh(const TargetProcess& process)
{
    process_ = process;
    observation_ = {};
    if (detected() && memory_.connect(process_.pid, process_.executable))
    {
        observation_ = memory_.refresh();
    }
    else if (process_.status == TargetStatus::notRunning)
    {
        memory_.detach();
    }
}

bool Game::canWrite() const
{
    return live() && memory_.writable();
}

} // namespace arena::cheat
