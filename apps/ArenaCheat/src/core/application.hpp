#pragma once

#include <raylib.h>

#include <filesystem>
#include <string>

namespace Arena::Cheat
{

class ApplicationWindow
{
public:
    ApplicationWindow();

    ~ApplicationWindow();

    ApplicationWindow(const ApplicationWindow&) = delete;
    ApplicationWindow& operator=(const ApplicationWindow&) = delete;

    bool ready() const
    {
        return IsWindowReady();
    }
    Font font() const
    {
        return font_;
    }
    std::filesystem::path directory() const;

private:
    bool ownsFont() const;

    std::string directory_;
    Font font_{};
};

int runApplication();

} // namespace Arena::Cheat
