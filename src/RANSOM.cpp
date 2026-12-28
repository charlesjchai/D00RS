#include "RANSOM.hpp"
#include "point-color.hpp"
#include "wrappers.hpp"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <cstdint>

using Ransom::IntroResult;
using Ransom::RendererPtr;
using Ransom::TexturePtr;
using Ransom::WindowPtr;

namespace {
void staticifyTexture(SDL_Texture* texture, int height) {
    void* pixels;
    int pitch;
    if (SDL_LockTexture(texture, nullptr, &pixels, &pitch)) {
        std::uint32_t* pixelData{static_cast<std::uint32_t*>(pixels)};
        int pixelCount = (pitch / 4) * height;
        for (int i = 0; i < pixelCount; i++) {
            Uint8 red = SDL_rand(256);
            pixelData[i] = (0xFF << 24) | (red << 16);
        }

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
                              const std::string& faceImg,
                              const std::string& signImg,
                              const std::string& staticImgPrefix,
                              const std::string& staticImgSuffix) {
    // This is the resolution of the face and the sign images
    constexpr Point2 IMG_SIZE{180, 180};
    SDL_PropertiesID props{SDL_CreateProperties()};
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER,
                          SDL_rand(screenDims.x - IMG_SIZE.x + 1));
    // Need exclusive range
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER,
                          SDL_rand(screenDims.y - IMG_SIZE.y + 1));
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER,
                          IMG_SIZE.x);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER,
                          IMG_SIZE.y);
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
    SDL_SetRenderVSync(renderer.get(), 1);

    TexturePtr face{IMG_LoadTexture(renderer.get(), faceImg.data())};
    TexturePtr stopSign{IMG_LoadTexture(renderer.get(), signImg.data())};
    TexturePtr staticTexture{SDL_CreateTexture(
        renderer.get(), SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        screenDims.x, screenDims.y)};
    if (!face || !stopSign) {
        SDL_Log("ERROR: Failed to load still face image: %s", SDL_GetError());
        return IntroResult::Error;
    }
    // Need very sharp pixelated face
    SDL_SetTextureScaleMode(face.get(), SDL_SCALEMODE_NEAREST);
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
            if (state == State::Stop &&
                (event.type == SDL_EVENT_KEY_DOWN ||
                 event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                 event.type == SDL_EVENT_MOUSE_WHEEL ||
                 event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
                triggered = IntroResult::Moved;
        }
        float currX, currY;
        SDL_GetGlobalMouseState(&currX, &currY);
        if (state == State::Stop && (currX != mouseX || currY != mouseY))
            triggered = IntroResult::Moved;
        SDL_GetGlobalMouseState(&mouseX, &mouseY);

        // Last chance to look at me.
        SDL_RaiseWindow(window.get());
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
                staticifyTexture(staticTexture.get(), screenDims.y);
                SDL_RenderTextureTiled(renderer.get(), staticTexture.get(),
                                       nullptr, 1.0f, nullptr);
            }
            // Texture bounds for center drawing
            int w, h;
            SDL_GetWindowSize(window.get(), &w, &h);
            SDL_FRect centerBounds{
                static_cast<float>(w / 2.0 - IMG_SIZE.x / 2.0),
                static_cast<float>(h / 2.0 - IMG_SIZE.y / 2.0), IMG_SIZE.x,
                IMG_SIZE.y};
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
    // The window exits late, have to do this
    SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 0);
    SDL_RenderClear(renderer.get());
    SDL_RenderPresent(renderer.get());
    return triggered;
}
