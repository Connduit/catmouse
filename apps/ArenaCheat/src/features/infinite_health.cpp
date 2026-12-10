#include "infinite_health.hpp"

#include "memory/memory.hpp"
#include "entity.hpp"

namespace arena::cheat
{

void applyInfiniteHealth(Memory& reader)
{
    reader.writePlayerHealth(Vitality{}.health);
}

} // namespace arena::cheat
