#include "RANSOM.hpp"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_video.h"
#include "shared.hpp"
#include "wrappers.hpp"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <algorithm>
#include <cstdint>
#include <execution>
#include <random>
#include <string>
#include <utility>
#include <variant>

namespace {
/**
 * @brief Maps a function onto a texture.
 *
 * @param texture The texture to be mapped.
 * @param height The height of the screen.
 * @param function The function to be applied, taking in a reference to a
 * uint32_t.
 * @note This function uses ARGB ordering.
 * @warning This function uses std::execution::par_unseq, so make sure to follow
 * its rules in the function argument.
 */
template <typename F>
void mapTexture(SDL_Texture* texture, int height, F&& function) {
    void* pixels;
    int pitch;
    Ransom::TextureLock lock{texture, &pixels, &pitch};
    auto* pixelData = static_cast<std::uint32_t*>(pixels);
    int pixelCount = (pitch / 4) * height;
    // I CAN TASTE THE PERFORMANCE
    std::for_each(std::execution::par_unseq, pixelData, pixelData + pixelCount,
                  std::forward<F>(function));
}
} // namespace

/**
 * The animation lasts for 1235 milliseconds, the first phase takes
 * ~550 milliseconds, then the window expands for the background. It then
 * disappears for a moment, and reappears with static.
 */
Ransom::IntroResult Ransom::drawIntro(Point2<int> screenDims,
                                      const std::string& soundPath,
                                      const std::string& faceImg,
                                      const std::string& signImg) {
    // This is the resolution of the face and the sign images
    constexpr Point2 FACE_DIMS{180, 180};
    Sound sound;
    try {
        sound = Sound{soundPath};
    } catch (const std::runtime_error& e) {
        SDL_Log("ERROR: Failed to load sound: %s", e.what());
        return IntroResult::Error;
    }

    SDL_PropertiesID props{SDL_CreateProperties()};
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER,
                          randInt(screenDims.x - FACE_DIMS.x));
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
    SDL_SetTextureScaleMode(stopSign.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetTextureScaleMode(staticTexture.get(), SDL_SCALEMODE_NEAREST);
    SDL_RaiseWindow(window.get());
    SDL_SetRenderVSync(renderer.get(), 1);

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

    constexpr int ANIMATION_DURATION{1235};
    constexpr int INITIAL_PHASE{550};
    constexpr int STOP_PHASE{680};
    constexpr int VANISH_PHASE{1000};
    constexpr int STATIC_PHASE{1120};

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
        if (state < State::Stop && start + STOP_PHASE < SDL_GetTicks()) {
            SDL_GetGlobalMouseState(&mouseX, &mouseY);
            SDL_RaiseWindow(window.get());
            state = State::Stop;
        }
        if (state < State::Vanish && start + VANISH_PHASE < SDL_GetTicks()) {
            state = State::Vanish;
        }
        if (state < State::Static && start + STATIC_PHASE < SDL_GetTicks()) {
            state = State::Static;
        }

        if (state != State::Vanish) {
            // Transparent background (in first phase)
            if (flags & static_cast<std::uint8_t>(Flag::Centered) ||
                state == State::Stop)
                SDL_SetRenderDrawColor(renderer.get(), 45, 0, 0, 255);
            else
                SDL_SetRenderDrawColor(renderer.get(),
                                       RGBAUnRAP(CColor::CLEAR));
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
            int scrW, scrH;
            SDL_GetWindowSize(window.get(), &scrW, &scrH);
            SDL_FRect centerBounds{
                static_cast<float>(scrW / 2.0f - FACE_DIMS.x / 2.0f),
                static_cast<float>(scrH / 2.0f - FACE_DIMS.y / 2.0f),
                FACE_DIMS.x, FACE_DIMS.y};
            if (state == State::Static)
                // Turn face red when static appears
                SDL_SetTextureColorMod(face.get(), RGBUnRAP(CColor::RED));
            SDL_RenderTexture(renderer.get(), face.get(), nullptr,
                              &centerBounds);
            SDL_SetTextureColorMod(face.get(), RGBUnRAP(CColor::WHITE));
            if (state == State::Stop)
                SDL_RenderTexture(renderer.get(), stopSign.get(), nullptr,
                                  &centerBounds);
        }
        SDL_RenderPresent(renderer.get());
    }
    return triggered;
}

/**
 * The animation first jumpscares the player with flashing red and white
 * static. It then shows a downloading loading bar with static starting
 * white and turning red. And at the end it flashes the screen red.
 */
bool Ransom::drawJumpscare(Point2<int> screenDims, const std::string& fontPath,
                           const std::string& jumpscareImg) {
    // Size of the jumpscare
    constexpr Point2 JUMPSCARE_DIMS{630, 630};
    // Size of download bar
    constexpr Point2 DOWNLOAD_DIMS{750, 50};
    constexpr int DOWNLOAD_SECTIONS{10};
    WindowPtr window;
    RendererPtr renderer;
    {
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
        window.reset(rawWindow);
        renderer.reset(rawRenderer);
    }
    FontPtr font{TTF_OpenFont(fontPath.c_str(), 40)};
    if (!font) {
        SDL_Log("ERROR: Failed to create font: %s", SDL_GetError());
        return false;
    }
    TexturePtr jumpscare{IMG_LoadTexture(renderer.get(), jumpscareImg.data())};
    TexturePtr staticTexture{SDL_CreateTexture(
        renderer.get(), SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        screenDims.x, screenDims.y)};
    TexturePtr downloadBar{
        SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA8888,
                          SDL_TEXTUREACCESS_TARGET, PointUnRAP(DOWNLOAD_DIMS))};
    TexturePtr downloadText;
    if (!jumpscare || !staticTexture || !downloadBar) {
        SDL_Log("ERROR: Failed to create texture: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(jumpscare.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetTextureScaleMode(staticTexture.get(), SDL_SCALEMODE_NEAREST);
    SDL_RaiseWindow(window.get());
    SDL_SetRenderVSync(renderer.get(), 1);

    // I yearn for Rust
    struct StateJumpscare {
        std::uint64_t startTick;
    };
    struct StateDownloading {
        std::uint64_t startTick;
        // Between 0-10
        std::uint8_t progress;
    };
    struct StateEnding {
        std::uint64_t startTick;
        // Color starts white, then turns red
        std::uint8_t redness;
    };
    using State = std::variant<StateJumpscare, StateDownloading, StateEnding>;
    std::uint64_t start{SDL_GetTicks()};
    State state{StateJumpscare{start}};
    enum class Flag : std::uint8_t {
        Static = 1 << 0,
    };
    std::uint8_t flags{static_cast<std::uint8_t>(Flag::Static)};

    constexpr int ANIMATION_DURATION{2300};
    constexpr int DOWNLOAD_PHASE{1120};
    constexpr int ENDING_PHASE{2000};

    while (start + ANIMATION_DURATION > SDL_GetTicks()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Don't focus on ending
            if (!std::holds_alternative<StateEnding>(state) &&
                event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
                SDL_RaiseWindow(window.get());
        }

        if (std::holds_alternative<StateJumpscare>(state) &&
            start + DOWNLOAD_PHASE < SDL_GetTicks()) {
            // Generate download text
            SurfacePtr surface{TTF_RenderText_Blended(font.get(), "DOWNLOADING",
                                                      0, CColor::WHITE)};
            downloadText.reset(
                SDL_CreateTextureFromSurface(renderer.get(), surface.get()));
            // Draw downloading bar
            SDL_SetRenderTarget(renderer.get(), downloadBar.get());
            SDL_SetRenderDrawColor(renderer.get(), 220, 50, 50, 255);
            SDL_RenderClear(renderer.get());
            constexpr int OUTLINE_THICKNESS{2};
            SDL_FRect inside{OUTLINE_THICKNESS, OUTLINE_THICKNESS,
                             DOWNLOAD_DIMS.x - OUTLINE_THICKNESS * 2,
                             DOWNLOAD_DIMS.y - OUTLINE_THICKNESS * 2};
            SDL_SetRenderDrawColor(renderer.get(), RGBAUnRAP(CColor::BLACK));
            SDL_RenderFillRect(renderer.get(), &inside);
            SDL_SetRenderTarget(renderer.get(), nullptr);
            state = StateDownloading{.startTick = SDL_GetTicks()};
        }
        if (!std::holds_alternative<StateEnding>(state) &&
            start + ENDING_PHASE < SDL_GetTicks()) {
            flags &= ~static_cast<std::uint8_t>(Flag::Static);
            state = StateEnding{.startTick = SDL_GetTicks()};
        }

        SDL_SetRenderDrawColor(renderer.get(), RGBAUnRAP(CColor::BLACK));
        SDL_RenderClear(renderer.get());
        if (flags & static_cast<std::uint8_t>(Flag::Static)) {
            constexpr int AVERAGE_FLASH_DURATION{200};
            // Make static white every ~200 ms
            if (std::holds_alternative<StateJumpscare>(state) &&
                SDL_GetTicks() / randInt(AVERAGE_FLASH_DURATION * 2) % 2)
                mapTexture(staticTexture.get(), screenDims.y,
                           [](std::uint32_t& p) {
                               double val{std::clamp(
                                   std::normal_distribution<double>{
                                       127.5, 127.5}(gRand),
                                   0.0, 255.0)};
                               std::uint32_t a{static_cast<std::uint32_t>(val)};
                               p = (a << 24) | (a << 16) | (a << 8) | a;
                           });
            else if (const StateDownloading* statePtr{
                         std::get_if<StateDownloading>(&state)}) {
                mapTexture(staticTexture.get(), screenDims.y,
                           [statePtr](std::uint32_t& p) {
                               std::uint32_t a{randInt<std::uint32_t>(255)};
                               // Slowly turn static from white to red depending
                               // on frame
                               float redness{std::clamp(
                                   1 - (SDL_GetTicks() - statePtr->startTick) /
                                           static_cast<float>(ENDING_PHASE -
                                                              DOWNLOAD_PHASE),
                                   0.0f, 1.0f)};
                               std::uint32_t decreaser{
                                   static_cast<uint32_t>(a * redness)};
                               p = (0xFF << 24) | (a << 16) | (decreaser << 8) |
                                   decreaser;
                           });
            } else
                mapTexture(staticTexture.get(), screenDims.y,
                           [](std::uint32_t& p) {
                               p = (0xFF << 24) | (randInt(255) << 16);
                           });
            SDL_RenderTextureTiled(renderer.get(), staticTexture.get(), nullptr,
                                   1.0f, nullptr);
        }
        if (const StateJumpscare* statePtr{
                std::get_if<StateJumpscare>(&state)}) {
            // Only shake every 40 ms
            std::mt19937_64 mt{SDL_GetTicks() / 40};
            std::uniform_real_distribution<float> range{0.0f, 360.0f};
            constexpr float SHAKE_INTENSITY{4.0f};
            constexpr float GROWTH_FACTOR{0.0002f};
            // Grows slowly over time
            Point2<float> newDims{
                static_cast<float>(
                    JUMPSCARE_DIMS.x *
                    ((SDL_GetTicks() - statePtr->startTick) * GROWTH_FACTOR +
                     1)),
                static_cast<float>(
                    JUMPSCARE_DIMS.y *
                    ((SDL_GetTicks() - statePtr->startTick) * GROWTH_FACTOR +
                     1))};
            int scrW, scrH;
            SDL_GetWindowSize(window.get(), &scrW, &scrH);
            SDL_FRect dstRect{
                static_cast<float>(scrW / 2.0f - newDims.x / 2.0f) +
                    std::cosf(range(mt)) * SHAKE_INTENSITY,
                static_cast<float>(scrH / 2.0f - newDims.y / 2.0f) +
                    std::sinf(range(mt)) * SHAKE_INTENSITY,
                newDims.x, newDims.y};
            // Turn it red and tilt every 50 ms
            constexpr int REDDEN_TILT_INTERVAL{50};
            if (SDL_GetTicks() / REDDEN_TILT_INTERVAL % 2) {
                SDL_SetTextureColorMod(jumpscare.get(), RGBUnRAP(CColor::RED));
                SDL_RenderTextureRotated(
                    renderer.get(), jumpscare.get(), nullptr, &dstRect,
                    std::uniform_real_distribution{-5.0, 5.0}(mt), nullptr,
                    SDL_FLIP_NONE);
                SDL_SetTextureColorMod(jumpscare.get(),
                                       RGBUnRAP(CColor::WHITE));
            }
            SDL_RenderTexture(renderer.get(), jumpscare.get(), nullptr,
                              &dstRect);
        } else if (StateDownloading *
                   statePtr{std::get_if<StateDownloading>(&state)}) {
            int scrW, scrH;
            SDL_GetWindowSize(window.get(), &scrW, &scrH);
            constexpr float GROWTH_FACTOR{0.2f};
            Point2<float> biggerBar{
                DOWNLOAD_DIMS.x *
                    (static_cast<float>(SDL_GetTicks() - statePtr->startTick) /
                         (ENDING_PHASE - DOWNLOAD_PHASE) * GROWTH_FACTOR +
                     0.8f),
                DOWNLOAD_DIMS.y *
                    (static_cast<float>(SDL_GetTicks() - statePtr->startTick) /
                         (ENDING_PHASE - DOWNLOAD_PHASE) * GROWTH_FACTOR +
                     0.8f)};
            Point2<float> biggerText{
                downloadText->w *
                    (static_cast<float>(SDL_GetTicks() - statePtr->startTick) /
                         (ENDING_PHASE - DOWNLOAD_PHASE) * GROWTH_FACTOR +
                     0.8f),
                downloadText->h *
                    (static_cast<float>(SDL_GetTicks() - statePtr->startTick) /
                         (ENDING_PHASE - DOWNLOAD_PHASE) * GROWTH_FACTOR +
                     0.8f)};
            constexpr int BAR_Y_OFF{30};
            constexpr int TEXT_Y_OFF{-25};
            SDL_FRect barRect{
                static_cast<float>(scrW / 2.0f - biggerBar.x / 2.0f),
                static_cast<float>(scrH / 2.0f - biggerBar.y / 2.0f +
                                   BAR_Y_OFF),
                static_cast<float>(biggerBar.x),
                static_cast<float>(biggerBar.y)};
            SDL_FRect textRect{
                static_cast<float>(scrW / 2.0f - biggerText.x / 2.0f),
                static_cast<float>(scrH / 2.0f - biggerText.y / 2.0f +
                                   TEXT_Y_OFF),
                static_cast<float>(biggerText.x),
                static_cast<float>(biggerText.y)};

            std::mt19937_64 mt{SDL_GetTicks() / 30};
            std::uniform_int_distribution<int> barDist{-8, 6};
            std::uniform_int_distribution<int> textDist{-6, 4};
            barRect.x += barDist(mt);
            barRect.y += barDist(mt);
            textRect.x += textDist(mt);
            textRect.y += textDist(mt);
            std::uniform_real_distribution<double> angleDist{-2.0, 2.0};
            SDL_RenderTextureRotated(renderer.get(), downloadBar.get(), nullptr,
                                     &barRect, angleDist(mt), nullptr,
                                     SDL_FLIP_NONE);
            SDL_RenderTextureRotated(renderer.get(), downloadText.get(),
                                     nullptr, &textRect, angleDist(mt), nullptr,
                                     SDL_FLIP_NONE);
            constexpr int PROGRESS_INTERVAL{(ENDING_PHASE - DOWNLOAD_PHASE) /
                                            DOWNLOAD_SECTIONS};
            if (statePtr->startTick + statePtr->progress * PROGRESS_INTERVAL <=
                SDL_GetTicks()) {
                SDL_SetRenderTarget(renderer.get(), downloadBar.get());

                constexpr int OUTLINE_THICKNESS{5};
                // Current section of the loading bar
                SDL_FRect barSection{
                    statePtr->progress * (static_cast<float>(DOWNLOAD_DIMS.x) /
                                          DOWNLOAD_SECTIONS) +
                        OUTLINE_THICKNESS,
                    OUTLINE_THICKNESS,
                    static_cast<float>(DOWNLOAD_DIMS.x) / DOWNLOAD_SECTIONS -
                        OUTLINE_THICKNESS * 2,
                    DOWNLOAD_DIMS.y - OUTLINE_THICKNESS * 2};
                SDL_SetRenderDrawColor(renderer.get(), RGBAUnRAP(CColor::RED));
                SDL_RenderFillRect(renderer.get(), &barSection);
                SDL_SetRenderTarget(renderer.get(), nullptr);
                // Add periods depending on progress
                std::string downloading{
                    std::string{"DOWNLOADING"} +
                    std::string(statePtr->progress % 4, '.')};
                SurfacePtr surface{TTF_RenderText_Blended(
                    font.get(), downloading.c_str(), 0, CColor::WHITE)};
                downloadText.reset(SDL_CreateTextureFromSurface(renderer.get(),
                                                                surface.get()));
                statePtr->progress++;
            }
        } else {
            // Ending
            auto& stateEnd{std::get<StateEnding>(state)};
            SDL_SetRenderDrawColor(renderer.get(), 255, 255 - stateEnd.redness,
                                   255 - stateEnd.redness, 255);
            SDL_RenderClear(renderer.get());
            stateEnd.redness = (SDL_GetTicks() - stateEnd.startTick) *
                               static_cast<float>(255.0f / (ANIMATION_DURATION -
                                                            ENDING_PHASE));
            SDL_SetWindowSize(
                window.get(),
                screenDims.x * ((255 - stateEnd.redness) / 255.0f),
                screenDims.y * ((255 - stateEnd.redness) / 255.0f));
            SDL_SetWindowPosition(window.get(), SDL_WINDOWPOS_CENTERED,
                                  SDL_WINDOWPOS_CENTERED);
        }
        SDL_RenderPresent(renderer.get());
    }
    return true;
}

Ransom::WindowsResult Ransom::drawWindows(
    Point2<int> screenDims, const std::string& musicPath,
    const std::string& fontPath, const std::string& smallFaceImg,
    const std::string& windowFaceImg, const std::string& coinImg,
    std::span<const std::string> windowImgs,
    std::span<const std::string> windowNames) {
    constexpr Point2 MAIN_WINDOW_SIZE{600, 400};
    constexpr Point2 WINDOW_IMG_SIZE{200, 165};
    constexpr Point2 COIN_IMG_SIZE{50, 50};

    WindowPtr mainWindow;
    RendererPtr mainRenderer;
    {
        SDL_Window* rawWindow;
        SDL_Renderer* rawRenderer;
        if (!SDL_CreateWindowAndRenderer("RANS0M", PointUnRAP(MAIN_WINDOW_SIZE),
                                         0, &rawWindow, &rawRenderer)) {
            SDL_Log("ERROR: Failed to create jumpscare window/renderer: %s",
                    SDL_GetError());
            return WindowsResult::Error;
        }
        mainWindow.reset(rawWindow);
        mainRenderer.reset(rawRenderer);
    }
    FontPtr font{TTF_OpenFont(fontPath.c_str(), 40)};
    if (!font) {
        SDL_Log("ERROR: Failed to create font: %s", SDL_GetError());
        return WindowsResult::Error;
    }
    TexturePtr coinTexture{IMG_LoadTexture(mainRenderer.get(), coinImg.data())};
    TexturePtr coinsText;

    Sound music;
    try {
        music = Sound{musicPath};
    } catch (const std::runtime_error& e) {
        SDL_Log("ERROR: Failed to load sound: %s", e.what());
        return WindowsResult::Error;
    }

    int coinsRemaining{500};
    {
        SurfacePtr surface{TTF_RenderText_Blended(
            font.get(), std::to_string(coinsRemaining).c_str(), 0,
            CColor::WHITE)};
        coinsText.reset(
            SDL_CreateTextureFromSurface(mainRenderer.get(), surface.get()));
    }

    std::uint64_t start{SDL_GetTicks()};
    // 90 seconds
    constexpr int DURATION{90000};

    while (start + DURATION > SDL_GetTicks()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.window.windowID == SDL_GetWindowID(mainWindow.get()) &&
                event.type == SDL_EVENT_WINDOW_MINIMIZED)
                SDL_RestoreWindow(mainWindow.get());
        }
        SDL_SetRenderDrawColor(mainRenderer.get(), 240, 20, 10, 255);
        SDL_RenderClear(mainRenderer.get());
        constexpr int PADDING{10};
        constexpr SDL_FRect textBox{PADDING, MAIN_WINDOW_SIZE.y / 2.0f - 40,
                                    MAIN_WINDOW_SIZE.x - PADDING * 2,
                                    MAIN_WINDOW_SIZE.y / 2.6f};
        constexpr SDL_FRect coinsBox{PADDING, textBox.y + textBox.h + PADDING,
                                     200 - PADDING,
                                     MAIN_WINDOW_SIZE.y - coinsBox.y - PADDING};
        constexpr SDL_FRect timerBox{coinsBox.x + coinsBox.w + PADDING,
                                     textBox.y + textBox.h + PADDING,
                                     MAIN_WINDOW_SIZE.x - timerBox.x - PADDING,
                                     MAIN_WINDOW_SIZE.y - timerBox.y - PADDING};
        SDL_SetRenderDrawColor(mainRenderer.get(), RGBAUnRAP(CColor::BLACK));
        SDL_RenderFillRect(mainRenderer.get(), &textBox);
        SDL_RenderFillRect(mainRenderer.get(), &coinsBox);
        SDL_SetRenderDrawColor(mainRenderer.get(), RGBAUnRAP(CColor::WHITE));
        SDL_RenderRect(mainRenderer.get(), &textBox);
        SDL_RenderRect(mainRenderer.get(), &coinsBox);
        SDL_RenderRect(mainRenderer.get(), &timerBox);
        SDL_FRect coinsTextRect{
            coinsBox.x + 10, coinsBox.y + (coinsBox.h - coinsText->h) / 2,
            static_cast<float>(coinsText->w), static_cast<float>(coinsText->h)};
        SDL_FRect coinRect{coinsBox.x + coinsBox.w - COIN_IMG_SIZE.y - 20,
                           coinsBox.y + (coinsBox.h - COIN_IMG_SIZE.y) / 2,
                           PointUnRAP(COIN_IMG_SIZE)};
        SDL_SetTextureColorMod(coinsText.get(), RGBUnRAP(CColor::YELLOW));
        SDL_RenderTexture(mainRenderer.get(), coinsText.get(), nullptr,
                          &coinsTextRect);
        SDL_SetTextureColorMod(coinsText.get(), RGBUnRAP(CColor::WHITE));
        SDL_RenderTexture(mainRenderer.get(), coinTexture.get(), nullptr,
                          &coinRect);
        SDL_RenderPresent(mainRenderer.get());
    }
    return WindowsResult::Lost;
}