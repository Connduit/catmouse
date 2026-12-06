#include "local_socket.hpp"

#include <raylib.h>

#include <exception>
#include <sstream>

namespace {

constexpr Color background{17, 23, 32, 255};
constexpr Color panel{29, 38, 51, 255};
constexpr Color outline{58, 72, 90, 255};
constexpr Color text{234, 242, 248, 255};
constexpr Color muted{162, 180, 196, 255};
constexpr Color accent{125, 225, 189, 255};

struct LiveState {
    int health{}, fullHealth{}, rounds{}, capacity{}, reserve{};
};

class Connection {
public:
    explicit Connection(std::uint16_t port) : port_(port) {}

    void update(double now) {
        if (connected && now - lastResponse_ > 1.0) {
            connected = infiniteHealth = infiniteAmmo = false;
            timedOut = true;
        }

        for (int count = 0; count < 8; ++count) {
            const auto packet = socket_.receive();
            if (!packet) {
                break;
            }
            if (packet->port != port_) {
                continue;
            }

            std::istringstream response(packet->text);
            std::string version;
            std::uint64_t reply{};
            LiveState incoming;
            if (!(response >> version >> reply >> incoming.health >> incoming.fullHealth >>
                  incoming.rounds >> incoming.capacity >> incoming.reserve) ||
                version != "arena-state-v1" || reply <= lastReply_ || reply > sequence_) {
                continue;
            }
            lastReply_ = reply;
            lastResponse_ = now;
            state = incoming;
            connected = true;
            timedOut = false;
        }

        if (now >= nextRequest_) {
            nextRequest_ = now + 0.025;
            std::ostringstream request;
            request << "arena-test-v1 " << ++sequence_ << ' '
                    << (connected && infiniteHealth ? state.fullHealth : -1) << ' '
                    << (connected && infiniteAmmo ? state.capacity : -1);
            socket_.send(port_, request.str());
        }
    }

    LiveState state;
    bool connected{}, timedOut{}, infiniteHealth{}, infiniteAmmo{};

private:
    arena::dev::LocalSocket socket_{0};
    std::uint16_t port_;
    std::uint64_t sequence_{}, lastReply_{};
    double lastResponse_{}, nextRequest_{};
};

constexpr Rectangle portBox{25, 104, 114, 36};
constexpr Rectangle connectionButton{151, 104, 133, 36};
constexpr Rectangle healthButton{350, 218, 88, 38};
constexpr Rectangle ammoButton{350, 296, 88, 38};

void label(Font font, const char* value, float x, float y, float size, Color color = text) {
    DrawTextEx(font, value, {x, y}, size, 0.5f, color);
}

void button(Font font, Rectangle bounds, const char* value, bool enabled, bool highlighted) {
    const bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
    const Color fill = highlighted ? accent : hovered ? outline : panel;
    DrawRectangleRounded(bounds, 0.25f, 8, fill);
    const float width = MeasureTextEx(font, value, 18, 0.5f).x;
    label(font, value, bounds.x + (bounds.width - width) / 2, bounds.y + (bounds.height - 18) / 2,
          18, highlighted ? background : enabled ? text : muted);
}

} // namespace

int main(int argc, char** argv) {
    std::string port = std::to_string(arena::dev::defaultPort);
    std::string error;
    bool autoConnect = false;
    if (argc == 3 && std::string_view(argv[1]) == "--port") {
        try {
            port = std::to_string(arena::dev::parsePort(argv[2]));
            autoConnect = true;
        } catch (const std::exception& exception) {
            error = exception.what();
        }
    } else if (argc != 1) {
        error = "Usage: ArenaTest [--port PORT]";
    }

    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(478, 370, "ArenaTest");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(60);
    const std::string fontPath =
        std::string(GetApplicationDirectory()) + "AtkinsonHyperlegible-Regular.ttf";
    const Font font = LoadFontEx(fontPath.c_str(), 32, nullptr, 0);
    if (font.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }

    std::optional<Connection> connection;
    bool editPort = false;
    while (!WindowShouldClose()) {
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const auto hit = [&](Rectangle bounds) {
            return click && CheckCollisionPointRec(GetMousePosition(), bounds);
        };
        if (click) {
            editPort = !connection && hit(portBox);
        }
        if (editPort) {
            for (int key = GetCharPressed(); key != 0; key = GetCharPressed()) {
                if (key >= '0' && key <= '9' && port.size() < 5) {
                    port += static_cast<char>(key);
                }
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !port.empty()) {
                port.pop_back();
            }
        }

        if (autoConnect || hit(connectionButton) || (editPort && IsKeyPressed(KEY_ENTER))) {
            autoConnect = editPort = false;
            error.clear();
            if (connection) {
                connection.reset();
            } else {
                try {
                    connection.emplace(arena::dev::parsePort(port));
                } catch (const std::exception& exception) {
                    error = exception.what();
                }
            }
        }

        if (connection) {
            if (connection->connected && hit(healthButton)) {
                connection->infiniteHealth = !connection->infiniteHealth;
            }
            if (connection->connected && hit(ammoButton)) {
                connection->infiniteAmmo = !connection->infiniteAmmo;
            }
            connection->update(GetTime());
        }
        const bool connected = connection && connection->connected;
        const bool health = connected && connection->infiniteHealth;
        const bool ammo = connected && connection->infiniteAmmo;

        BeginDrawing();
        ClearBackground(background);
        label(font, "ArenaTest", 24, 21, 34);
        label(font, "Live ArenaLab controls", 25, 60, 19, muted);

        DrawRectangleRec(portBox, panel);
        DrawRectangleLinesEx(portBox, 1, editPort ? accent : outline);
        label(font, port.c_str(), 37, 111, 21, connection ? muted : text);
        button(font, connectionButton, connection ? "Disconnect" : "Connect", true, !connection);
        label(font, "Local port", 298, 113, 17, muted);

        const char* status = "Start ArenaLab with its Debug test port.";
        if (connection) {
            status = connected ? "Connected to ArenaLab" :
                     connection->timedOut ? "Connection lost. Scenarios off." : "Waiting for ArenaLab...";
        }
        label(font, error.empty() ? status : error.c_str(), 25, 153, 18, connected ? accent : muted);
        DrawLine(25, 188, 453, 188, outline);

        DrawRectangleRounded({25, 202, 428, 70}, 0.14f, 8, panel);
        DrawRectangleRounded({25, 280, 428, 70}, 0.14f, 8, panel);
        label(font, "Infinite health", 40, 210, 23);
        label(font, connected ? TextFormat("HP %d / %d", connection->state.health,
                                            connection->state.fullHealth) : "HP unavailable",
              40, 239, 17, muted);
        label(font, "Infinite ammunition", 40, 288, 23);
        label(font, connected ? TextFormat("Ammo %d / %d  +  %d reserve", connection->state.rounds,
                                            connection->state.capacity, connection->state.reserve) :
                                "Ammo unavailable",
              40, 317, 17, muted);
        button(font, healthButton, health ? "On" : "Off", connected, health);
        button(font, ammoButton, ammo ? "On" : "Off", connected, ammo);
        EndDrawing();
    }
    UnloadFont(font);
    CloseWindow();
}
