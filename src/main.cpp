#include "RANSOM.hpp"
#include "shared.hpp"
#include "wrappers.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <array>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#define PROGRAM_NAME "A-90-RANSOM"
using namespace Ransom;

#ifdef _WIN32
#include <windows.h>
#endif
namespace fs = std::filesystem;
namespace {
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
    if (const char* env_p = std::getenv("A90_RANSOM_ASSETS_PATH");
        env_p && fs::is_directory(env_p)) {
        return env_p;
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

    if (const char* env_p = std::getenv("HOME")) {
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

std::optional<Point2<>> getScreenResolution() {
    const SDL_DisplayMode* mode{
        SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay())};
    if (!mode)
        return std::nullopt;
    return Point2{mode->w, mode->h};
}
std::vector<std::string> filesInDirectory(std::string_view folderPath) {
    std::vector<std::string> files;
    if (fs::is_directory(folderPath)) {
        for (const auto& entry : fs::directory_iterator(folderPath)) {
            if (entry.is_regular_file()) {
                files.push_back(entry.path().string());
            }
        }
    }
    return files;
}

// true = success, false = fail
bool procedure() {
    const Point2 SCR_DIMS{getScreenResolution().value()};
    fs::path assetsDir;
    auto assetsOptional = findAssetsPath();
    if (assetsOptional) {
        assetsDir = *assetsOptional;
    } else {
        SDL_Log("ERROR: No assets folder path found.");
        return false;
    }

    IntroResult introRes;
    if ((introRes = drawIntro(
             SCR_DIMS, (assetsDir / "RANSOM-intro.wav").string(),
             (assetsDir / "RANSOM-small-face.png").string(),
             (assetsDir / "RANSOM-stop.png").string())) == IntroResult::Error) {
        SDL_Log("ERROR: Failed to draw ransom's intro.");
        return false;
    }
    if (introRes != IntroResult::Moved)
        return true;
    SDL_Delay(30);
    Sound jumpscareSound;
    try {
        jumpscareSound =
            Ransom::Sound{(assetsDir / "RANSOM-scream.wav").string()};
    } catch (const std::runtime_error& e) {
        SDL_Log("ERROR: Failed to load sound: %s", e.what());
        return false;
    }
    if (!drawJumpscare(
            SCR_DIMS,
            (assetsDir / "Arimo" / "static" / "Arimo-Bold.ttf").string(),
            (assetsDir / "RANSOM-scary.png").string())) {
        SDL_Log("ERROR: Failed to draw ransom's jumpscare.");
        return false;
    }
    constexpr std::array<std::string, 11> windowNames{
        "",           "RANS0MRANS0M", "RANASOM",
        "Untitled",   "ENCRYPTION",   "I FOUND YOU",
        "RANSOM.exe", "_____",        "YOU ARE AN IDIOT",
        "times up",   "ERROR"};
    WindowsResult windowRes;
    if ((windowRes = drawWindows(
             SCR_DIMS, (assetsDir / "RANSOM-music.wav").string(),
             (assetsDir / "Arimo" / "static" / "Arimo-Bold.ttf").string(),
             (assetsDir / "RANSOM-small-face.png").string(),
             (assetsDir / "RANSOM-window-face.png").string(),
             (assetsDir / "Coin.png").string(),
             filesInDirectory((assetsDir / "Window-Images").string()),
             windowNames)) == WindowsResult::Error) {
        SDL_Log("ERROR: Failed to draw ransom's jumpscare.");
        return false;
    }
    return true;
}
} // namespace

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) || !TTF_Init()) {
        SDL_Log("ERROR: Initializing SDL failed: %s", SDL_GetError());
        return 1;
    }
    // Delete RAII objects before SDL_Quit()
    if (!procedure()) {
        SDL_Log("An error occured when running the program.");
        SDL_Quit();
        return 0;
    }
    TTF_Quit();
    SDL_Quit();
    return 0;
}
