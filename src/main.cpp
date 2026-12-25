#include "RANSOM.hpp"
#include "point-color.hpp"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <optional>

#define PROGRAM_NAME "A-90-RANSOM"

#ifdef _WIN32
#include <windows.h>
#endif
namespace fs = std::filesystem;
/**
 * @brief Finds the assets folder path.
 *
 * Finds the assets folder path in the following search order:
 * 1. The environment variable "A90_RANSOM_ASSETS_PATH".
 * 2. The current directory.
 * 3. A system install path
 * @return The path to the folder, std::nullopt if not found or
 *         if it is not a directory.
 * @note This function returns an fs::path, not a string.
 * @note If the returned path is not std::nullopt, it always
 *       exists.
 */
std::optional<fs::path> findAssetsPath() {
    // 1. Environment variable
    if (const char* env_p = std::getenv("A90_RANSOM_ASSETS_PATH")) {
        if (fs::is_directory(env_p)) {
            return env_p;
        }
        // ENV is invalid, continue!
    }

    // Executable directory on Windows, current directory elsewhere
    fs::path curDir;
#if defined(__unix__) || (defined(__APPLE__) && defined(__MACH__))
    // 2. Current directory
    curDir = fs::current_path();
#elif defined(_WIN32)
    wchar_t buffer[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    curDir = fs::path{buffer}.parent_path();
#else
#error "Unsupported operating system"
#endif
    if (fs::is_directory(curDir / "assets"))
        return curDir / "assets";
#ifdef _WIN32
    // Search %LOCALAPPDATA%
    PWSTR rawPath{nullptr};
    HRESULT hr{SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT,
                                    nullptr, &rawPath)};
    if (FAILED(hr) || rawPath == nullptr) {
        return std::nullopt;
    }
    fs::path localAppData{rawPath};
    CoTaskMemFree(rawPath);

    if (fs::is_directory(localAppData / PROGRAM_NAME / "assets"))
        return localAppData / PROGRAM_NAME / "assets";
#else

    if (const char* env_p = std::getenv("PATH")) {
        std::string home{env_p};
        home += "/.local/share";
        for (const char* prefix : {static_cast<const char*>(home.data()),
                                   "/usr/local/share", "/usr/share"}) {
            fs::path p = fs::path{prefix} / PROGRAM_NAME / "assets";
            if (fs::is_directory(p))
                return p;
        }

    } else {
        for (const char* prefix : {"/usr/local/share", "/usr/share"}) {
            fs::path p = fs::path{prefix} / PROGRAM_NAME / "assets";
            if (fs::is_directory(p))
                return p;
        }
    }

#endif
    // If not found anything, we're screwed
    return std::nullopt;
}

std::optional<Point<>> getScreenResolution() {
    const SDL_DisplayMode* mode =
        SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    if (!mode)
        return std::nullopt;
    return Point{mode->w, mode->h};
}

int main() {
    SDL_SetLogOutputFunction(
        []([[maybe_unused]] void* userdata, [[maybe_unused]] int category,
           SDL_LogPriority priority, const char* message) {
            if (priority == SDL_LOG_PRIORITY_ERROR ||
                priority == SDL_LOG_PRIORITY_CRITICAL) {
                std::cerr << "[SDL Error Log]: " << message << '\n';
            }
        },
        nullptr);
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    const Point SCR_DIMS = getScreenResolution().value();

    /*SDL_Window* window;
    SDL_Renderer* renderer;
    if (!SDL_CreateWindowAndRenderer(
            "", PointUnRAP(SCR_DIMS),
            SDL_WINDOW_TRANSPARENT | SDL_WINDOW_BORDERLESS, &window,
            &renderer)) {
        SDL_Log("Failed to create window and renderer: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    if (!SDL_SetRenderVSync(renderer, 1)) {
        SDL_Log("Failed to set Vsync: %s", SDL_GetError());
    }*/

    fs::path assetsDir;
    try {
        assetsDir = findAssetsPath().value();
    } catch (const std::bad_optional_access&) {
        std::cerr << "ERROR: No assets folder path found.\n";
        return 1;
    }

    /*bool running = true;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);*/

    if (A90::drawStillFace((assetsDir / "RANSOM-still-face.png").c_str())) {
        std::cerr << "ERROR: Failed to load still face image.\n";
        SDL_Quit();
        return 1;
    }
    SDL_Quit();
    return 0;
}
