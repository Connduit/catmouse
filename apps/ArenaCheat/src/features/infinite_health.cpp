#include "infinite_health.hpp"

#include "core/memory/Memory.hpp"
#include "entity.hpp"

namespace arena::cheat
{

void applyInfiniteHealth(Memory& reader)
{
    reader.writePlayerHealth(Vitality{}.health);
}

} // namespace arena::cheat
