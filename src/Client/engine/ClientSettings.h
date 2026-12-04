#pragma once

#include <SFML/Window/VideoMode.hpp>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

struct ClientSettings {
    unsigned int width{1280};
    unsigned int height{720};
    unsigned int frameLimit{240};
    bool fullscreen{false};

    std::string apiHost{"127.0.0.1"};
    unsigned short apiPort{8080};
    std::optional<std::string> playerName = std::nullopt;

    static ClientSettings load(
        const std::string& startupPath = "Config/startup_settings.json",
        const std::string& path = "Config/settings.json"
    ) {
        namespace fs = std::filesystem;
        const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
        ClientSettings cfg{desktop.size.x, desktop.size.y, 60, false, "127.0.0.1", 8080, "Alon"};

        std::cout << "[Settings] CWD: " << fs::current_path() << "\n";

        auto findFile = [](const std::string& relPath) -> std::optional<fs::path> {
            const std::array<fs::path, 3> candidates = {
                fs::path(relPath),
                fs::path("src/Client") / relPath,
                fs::path("../src/Client") / relPath
            };
            for (const auto& candidate : candidates) {
                std::cout << "[Settings] Checking: " << fs::weakly_canonical(candidate)
                          << " -> " << (fs::exists(candidate) ? "FOUND" : "missing") << "\n";
                if (fs::exists(candidate)) {
                    return candidate;
                }
            }
            return std::nullopt;
        };

        std::optional<fs::path> activeFile = findFile(path);
        if (!activeFile) {
            activeFile = findFile(startupPath);
        }

        if (activeFile) {
            std::ifstream file(*activeFile);
            const nlohmann::json data = nlohmann::json::parse(file, nullptr, false);
            if (!data.is_discarded()) {
                std::cout << "[Settings] Active file: " << fs::weakly_canonical(*activeFile) << "\n";
                if (data.contains("window") && data["window"].is_object()) {
                    const auto& win = data["window"];
                    cfg.width = win.value("width", cfg.width);
                    cfg.height = win.value("height", cfg.height);
                    cfg.frameLimit = win.value("fps", cfg.frameLimit);
                    cfg.fullscreen = win.value("fullscreen", cfg.fullscreen);
                }
                if (data.contains("network") && data["network"].is_object()) {
                    const auto& net = data["network"];
                    cfg.apiHost = net.value("api_host", cfg.apiHost);
                    cfg.apiPort = net.value("api_port", cfg.apiPort);
                }
                if (data.contains("player") && data["player"].is_object()) {
                    const auto& player = data["player"];
                    if (player.contains("name") && player["name"].is_string()) {
                        cfg.playerName = player["name"].get<std::string>();
                    } else {
                        cfg.playerName = std::nullopt;
                    }
                }
            } else {
                std::cerr << "[Settings] INVALID JSON in: " << *activeFile << "\n";
            }
        } else {
            std::cerr << "[Settings] Neither settings.json nor startup_settings.json found!\n";
        }

        applyEnvOverrides(cfg);
        std::cout << "[Settings] Final -> " << cfg.width << "x" << cfg.height
                  << " @ " << cfg.frameLimit << "fps, fullscreen=" << cfg.fullscreen << "\n";
        return cfg;
    }

    bool save(const std::string& path = "Config/settings.json") const {
        const nlohmann::json data = {
            {"window", {
                {"width", width},
                {"height", height},
                {"fps", frameLimit},
                {"fullscreen", fullscreen}
            }},
            {"network", {
                {"api_host", apiHost},
                {"api_port", apiPort}
            }},
            {"player", {
            {"name", playerName ? nlohmann::json(*playerName) : nlohmann::json(nullptr)}
            }}
        };

        const std::filesystem::path outPath(path);
        if (outPath.has_parent_path()) {
            std::filesystem::create_directories(outPath.parent_path());
        }

        std::ofstream file(outPath);
        const bool ok = file.is_open();
        if (ok) {
            file << data.dump(2) << '\n';
        }
        return ok;
    }

private:
    static std::optional<unsigned int> parseUint(const char* raw, bool allowZero = false) {
        std::optional<unsigned int> result = std::nullopt;
        if (raw != nullptr) {
            try {
                const int parsed = std::stoi(raw);
                if (parsed > 0 || (allowZero && parsed == 0)) {
                    result = static_cast<unsigned int>(parsed);
                }
            } catch (...) {
                result = std::nullopt;
            }
        }
        return result;
    }

    static void applyEnvOverrides(ClientSettings& cfg) {
        if (const auto w = parseUint(std::getenv("WINDOW_WIDTH"))) {
            cfg.width = *w;
        }
        if (const auto h = parseUint(std::getenv("WINDOW_HEIGHT"))) {
            cfg.height = *h;
        }
        if (const auto fps = parseUint(std::getenv("WINDOW_FPS"), true)) {
            cfg.frameLimit = *fps;
        }
        if (const char* envFs = std::getenv("WINDOW_FULLSCREEN")) {
            const std::string val(envFs);
            cfg.fullscreen = (val == "1" || val == "true" || val == "TRUE");
        }
        if (const char* envHost = std::getenv("API_HOST")) {
            cfg.apiHost = envHost;
        }
        if (const auto port = parseUint(std::getenv("API_PORT"))) {
            if (*port <= 65535) {
                cfg.apiPort = static_cast<unsigned short>(*port);
            }
        }
    }
};