#include "infinite_health.hpp"

#include "memory/memory.hpp"
#include "entity.hpp"

namespace Arena::Cheat
{

void applyInfiniteHealth(Memory& reader)
{
    reader.writePlayerHealth(Vitality{}.health);
}

} // namespace Arena::Cheat
