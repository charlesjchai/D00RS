#include "RANSOM.hpp"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include "base.hpp"
#include "wrappers.hpp"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <cstdint>
#include <execution>
#include <functional>
#include <random>

using Ransom::IntroResult;
using Ransom::RendererPtr;
using Ransom::TexturePtr;
using Ransom::WindowPtr;

namespace {
/**
 * @brief Maps a function onto a texture.
 *
 * @param texture The texture to be mapped.
 * @param height The height of the screen.
<<<<<<< HEAD
 * @note This function uses ARGB ordering.
=======
 * @param function The function to be applied, taking in a reference to a
 * uint32_t.
 * @note This function uses ARGB ordering.
 * @warning This function uses std::execution::par_unseq, so make sure to follow
 * its rules in the function argument.
>>>>>>> 9890209 (Add jumpscare part 1)
 */
void mapTexture(SDL_Texture* texture, int height,
                std::function<void(std::uint32_t&)> function) {
    void* pixels;
    int pitch;
    if (SDL_LockTexture(texture, nullptr, &pixels, &pitch)) {
        std::uint32_t* pixelData = static_cast<std::uint32_t*>(pixels);
        int pixelCount = (pitch / 4) * height;
        // I CAN TASTE THE PERFORMANCE
        std::for_each(std::execution::par_unseq, pixelData,
                      pixelData + pixelCount, function);

        SDL_UnlockTexture(texture);
    }
}
} // namespace

/**
 * The animation lasts for 1235 milliseconds, the first phase takes
 * ~550 milliseconds, then the window expands for the background. It then
 * disappears for a moment, and reappears with static.
 */
IntroResult Ransom::drawIntro(Point2<int> screenDims,
                              const std::string& soundPath,
                              const std::string& faceImg,
                              const std::string& signImg,
                              const std::string& staticImgPrefix,
                              const std::string& staticImgSuffix) {
    // This is the resolution of the face and the sign images
    constexpr Point2 FACE_DIMS{180, 180};
    Ransom::Sound sound;
    try {
        sound = Ransom::Sound{soundPath};
    } catch (const std::runtime_error& e) {
        SDL_Log("ERROR: Failed to load sound: %s", e.what());
        return IntroResult::Error;
    }

    SDL_PropertiesID props{SDL_CreateProperties()};
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER,
                          randInt(screenDims.x - FACE_DIMS.x));
    // Need exclusive range
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER,
                          randInt(screenDims.y - FACE_DIMS.y));
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER,
                          FACE_DIMS.x);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER,
                          FACE_DIMS.y);
    // Borderless and transparent
    SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_BORDERLESS_BOOLEAN,
                           true);
    SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_TRANSPARENT_BOOLEAN,
                           true);

    WindowPtr window{SDL_CreateWindowWithProperties(props)};
    RendererPtr renderer{SDL_CreateRenderer(window.get(), nullptr)};
    if (!window || !renderer) {
        SDL_Log("ERROR: Failed to create still face window/renderer: %s",
                SDL_GetError());
        return IntroResult::Error;
    }
    SDL_DestroyProperties(props);

    TexturePtr face{IMG_LoadTexture(renderer.get(), faceImg.data())};
    TexturePtr stopSign{IMG_LoadTexture(renderer.get(), signImg.data())};
    TexturePtr staticTexture{SDL_CreateTexture(
        renderer.get(), SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        screenDims.x, screenDims.y)};
    if (!face || !stopSign || !staticTexture) {
        SDL_Log("ERROR: Failed to create texture: %s", SDL_GetError());
        return IntroResult::Error;
    }
    // Need very sharp pixelated face
    SDL_SetTextureScaleMode(face.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetTextureScaleMode(staticTexture.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetRenderVSync(renderer.get(), 1);
    SDL_RaiseWindow(window.get());

    std::uint64_t start{SDL_GetTicks()};
    float mouseX, mouseY;
    IntroResult triggered{IntroResult::NoMoved};
    enum class State {
        Intro,
        Stop,
        Vanish,
        Static,
    };
    State state{State::Intro};
    std::uint8_t flags{};
    enum class Flag : std::uint8_t {
        Centered = 1 << 0,
    };

    constexpr int ANIMATION_DURATION = 1235;
    constexpr int INITIAL_PHASE = 550;
    constexpr int STOP_PHASE = 680;
    constexpr int VANISH_PHASE = 1000;
    constexpr int STATIC_PHASE = 1120;

    while (start + ANIMATION_DURATION > SDL_GetTicks()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Start looking when the stop sign appears
            if (flags & static_cast<std::uint8_t>(Flag::Centered) &&
                (event.type == SDL_EVENT_KEY_DOWN ||
                 event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                 event.type == SDL_EVENT_MOUSE_WHEEL ||
                 event.type == SDL_EVENT_WINDOW_FOCUS_LOST ||
                 event.type == SDL_EVENT_WINDOW_FOCUS_GAINED))
                triggered = IntroResult::Moved;
            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
                // Last chance to look at me.
                SDL_RaiseWindow(window.get());
        }
        float currX, currY;
        SDL_GetGlobalMouseState(&currX, &currY);
        if (state == State::Stop && (currX != mouseX || currY != mouseY))
            triggered = IntroResult::Moved;
        SDL_GetGlobalMouseState(&mouseX, &mouseY);

        if (!(flags & static_cast<std::uint8_t>(Flag::Centered)) &&
            start + INITIAL_PHASE < SDL_GetTicks()) {
            // Some bad artifact appears on VSync, have to kill it
            SDL_RenderClear(renderer.get());
            SDL_RenderPresent(renderer.get());
            // Background is now active
            SDL_SetWindowPosition(window.get(), 0, 0);
            SDL_SetWindowSize(window.get(), screenDims.x, screenDims.y);
            flags |= static_cast<std::uint8_t>(Flag::Centered);
        }
        if (state != State::Stop && start + STOP_PHASE < SDL_GetTicks()) {
            SDL_GetGlobalMouseState(&mouseX, &mouseY);
            state = State::Stop;
        }
        if (state != State::Vanish && start + VANISH_PHASE < SDL_GetTicks()) {
            state = State::Vanish;
        }
        if (state != State::Static && start + STATIC_PHASE < SDL_GetTicks()) {
            state = State::Static;
        }

        if (state != State::Vanish) {
            // Transparent background (in first phase)
            if (flags & static_cast<std::uint8_t>(Flag::Centered) ||
                state == State::Stop)
                SDL_SetRenderDrawColor(renderer.get(), 45, 0, 0, 255);
            else
                SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 0);
            SDL_RenderClear(renderer.get());
            if (state == State::Static) {
                // Red static
                mapTexture(staticTexture.get(), screenDims.y,
                           [](std::uint32_t& p) {
                               p = (0xFF << 24) | (randInt(255) << 16);
                           });
                SDL_RenderTextureTiled(renderer.get(), staticTexture.get(),
                                       nullptr, 1.0f, nullptr);
            }
            // Texture bounds for center drawing
            int w, h;
            SDL_GetWindowSize(window.get(), &w, &h);
            SDL_FRect centerBounds{
                static_cast<float>(w / 2.0 - FACE_DIMS.x / 2.0),
                static_cast<float>(h / 2.0 - FACE_DIMS.y / 2.0), FACE_DIMS.x,
                FACE_DIMS.y};
            if (state == State::Static) {
                // Turn face red when static appears
                SDL_SetTextureColorMod(face.get(), 255, 0, 0);
                SDL_RenderTexture(renderer.get(), face.get(), nullptr,
                                  &centerBounds);
                SDL_SetTextureColorMod(face.get(), 255, 255, 255);
            }
            SDL_RenderTexture(renderer.get(), face.get(), nullptr,
                              &centerBounds);
            if (state == State::Stop)
                SDL_RenderTexture(renderer.get(), stopSign.get(), nullptr,
                                  &centerBounds);
        }
        SDL_RenderPresent(renderer.get());
    }
    return triggered;
}

/**
 * The animation first jumpscares the player, shows a downloading
 * loading bar, and flashes the screen red.
 */
bool drawJumpscare(Point2<int> screenDims, const std::string& soundPath,
                   const std::string& jumpscareImg) {
    // Size of the jumpscare
    constexpr Point2 JUMPSCARE_DIMS{640, 640};
    Ransom::Sound sound;
    try {
        sound = Ransom::Sound{soundPath};
    } catch (const std::runtime_error& e) {
        SDL_Log("ERROR: Failed to load sound: %s", e.what());
        return false;
    }
    SDL_Window* rawWindow;
    SDL_Renderer* rawRenderer;
    if (!SDL_CreateWindowAndRenderer("", PointUnRAP(screenDims),
                                     SDL_WINDOW_TRANSPARENT |
                                         SDL_WINDOW_BORDERLESS,
                                     &rawWindow, &rawRenderer)) {
        SDL_Log("ERROR: Failed to create jumpscare window/renderer: %s",
                SDL_GetError());
        return false;
    }
    WindowPtr window{rawWindow};
    RendererPtr renderer{rawRenderer};
    TexturePtr jumpscare{IMG_LoadTexture(renderer.get(), jumpscareImg.data())};
    TexturePtr staticTexture{SDL_CreateTexture(
        renderer.get(), SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        screenDims.x, screenDims.y)};
    if (!jumpscare || !staticTexture) {
        SDL_Log("ERROR: Failed to create texture: %s", SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(jumpscare.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetTextureScaleMode(staticTexture.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetRenderVSync(renderer.get(), 1);
    SDL_RaiseWindow(window.get());

    enum class State {
        Jumpscare,
        Downloading,
        Ending,
    };
    State state{State::Jumpscare};
    std::uint64_t start = SDL_GetTicks();
    enum class Flag : std::uint8_t {
        Static = 1 << 0,
    };
    std::uint8_t flags{static_cast<std::uint8_t>(Flag::Static)};
    // Used for when the elements shake
    std::uint64_t clock{SDL_GetTicks()};
    std::uint64_t accumulator{};

    constexpr int ANIMATION_DURATION = 2400;
    constexpr int INITIAL_PHASE = 1120;

    while (start + ANIMATION_DURATION > SDL_GetTicks()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
                SDL_RaiseWindow(window.get());
        }

        if (state != State::Downloading &&
            start + INITIAL_PHASE < SDL_GetTicks()) {
            state = State::Downloading;
        }

        std::uint64_t frameTime = SDL_GetTicks() - clock;
        clock = SDL_GetTicks();
        // Prevent spiral of death if the window lags
        if (frameTime > 250)
            frameTime = 250;
        accumulator += frameTime;

        SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255);
        SDL_RenderClear(renderer.get());
        if (flags & static_cast<std::uint8_t>(Flag::Static)) {
            mapTexture(staticTexture.get(), screenDims.y, [](std::uint32_t& p) {
                p = (0xFF << 24) | (randInt(255) << 16);
            });
            SDL_RenderTextureTiled(renderer.get(), staticTexture.get(), nullptr,
                                   1.0f, nullptr);
        }
        if (state == State::Jumpscare) {
            int w, h;
            SDL_GetWindowSize(window.get(), &w, &h);
            // Shift every 40 miliseconds
            std::mt19937_64 mt{SDL_GetTicks() / 40};
            std::uniform_real_distribution<float> range{0.0f, 360.0f};
            constexpr float SHAKE_INTENSITY = 4.0f;
            constexpr float GROWTH_FACTOR = 0.0002f;
            // Grows slowly over time
            Point2<float> newDims{
                static_cast<float>(
                    JUMPSCARE_DIMS.x *
                    ((SDL_GetTicks() - start) * GROWTH_FACTOR + 0.8)),
                static_cast<float>(
                    JUMPSCARE_DIMS.y *
                    ((SDL_GetTicks() - start) * GROWTH_FACTOR + 0.8))};
            SDL_FRect dstRect{static_cast<float>(w / 2.0 - newDims.x / 2.0) +
                                  std::cosf(range(mt)) * SHAKE_INTENSITY,
                              static_cast<float>(h / 2.0 - newDims.y / 2.0) +
                                  std::sinf(range(mt)) * SHAKE_INTENSITY,
                              newDims.x, newDims.y};
            // Turn it red and tilt every 50 ms
            constexpr int REDDEN_TILT_INTERVAL = 50;
            if (SDL_GetTicks() / REDDEN_TILT_INTERVAL % 2 == 0) {
                SDL_SetTextureColorMod(jumpscare.get(), 255, 0, 0);
                SDL_RenderTextureRotated(
                    renderer.get(), jumpscare.get(), nullptr, &dstRect,
                    std::uniform_real_distribution{-5.0, 5.0}(mt), NULL,
                    SDL_FLIP_NONE);
                SDL_SetTextureColorMod(jumpscare.get(), 255, 255, 255);
            } else
                SDL_RenderTexture(renderer.get(), jumpscare.get(), nullptr,
                                  &dstRect);
        }
        SDL_RenderPresent(renderer.get());
    }
    return true;
}
