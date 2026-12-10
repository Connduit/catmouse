#pragma once

#include <array>
#include <cstddef>

namespace arena
{
class Memory;
}

namespace arena::cheat
{

class SessionLog;

enum class FeatureId
{
    infiniteHealth,
    infiniteAmmo,
    aimbot,
    count
};

class FeatureManager
{
public:
    explicit FeatureManager(SessionLog& log);
    bool enabled(FeatureId id) const;
    void toggle(FeatureId id);
    void update(Memory& memory) const;

private:
    struct Feature
    {
        const char* name;
        void (*apply)(Memory&);
        bool enabled{};
    };

    SessionLog& log_;
    std::array<Feature, static_cast<std::size_t>(FeatureId::count)> features_;
};

} // namespace arena::cheat
