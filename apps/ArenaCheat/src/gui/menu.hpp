#pragma once

#include <raylib.h>

#include <string>

namespace Arena
{
enum class ObservationStatus;
enum class OBSERVATION_FRESHNESS;
}

namespace Arena::Cheat
{
class Game;
class FeatureManager;
struct TargetProcess;
}

class Menu
{
public:
    // Use the supplied font, game state, and feature settings for the menu.
    Menu(Font font, const Arena::Cheat::Game& game, Arena::Cheat::FeatureManager& features);
    // Handle settings navigation and feature-toggle clicks.
    void update(bool canWrite);
    // Render the menu for the current process and observation state.
    void draw(const Arena::Cheat::TargetProcess& process, Arena::ObservationStatus observationStatus,
              Arena::OBSERVATION_FRESHNESS freshness, bool canWrite) const;

private:
    // Show process detection, memory access, and snapshot freshness.
    void drawHeader(const Arena::Cheat::TargetProcess& process, Arena::ObservationStatus observationStatus,
                    Arena::OBSERVATION_FRESHNESS freshness, bool canWrite) const;
    // Show player health and its feature toggle.
    void drawHealth(bool detected, bool live, bool canWrite) const;
    // Show magazine and reserve ammunition and the ammo toggle.
    void drawAmmunition(bool detected, bool live, bool canWrite) const;
    // Show the aimbot status and toggle.
    void drawAimbot(bool detected, bool live, bool canWrite) const;
    // Show the movement speed feature and toggle.
    void drawSpeed(bool detected, bool live, bool canWrite) const;
    // Show position, view angles, and bot counts from a valid snapshot.
    void drawSnapshot() const;

    // Show position, view angles, and bot counts from valid state.
    void drawState() const;
    void drawSettings() const;
    void drawSettingsButton() const;
    // Draw a reusable information panel at the given vertical position.
    void drawCard(float y, const char* title, const char* value) const;
    // Draw a feature toggle with its current state and availability.
    void drawToggle(Rectangle bounds, bool on, bool canWrite) const;

    Font font_;
    const Arena::Cheat::Game& game_;
    Arena::Cheat::FeatureManager& features_;
    bool settings_{};
    bool editingSignature_{true};
    bool editingSpeed_{};
    std::string signatureInput_;
    std::string offsetInput_;
    std::string speedInput_;
    std::string settingsMessage_;
    bool espEnabled_{};
    bool snaplinesEnabled_{};

};
