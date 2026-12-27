#include "RANSOM.hpp"
#include "point-color.hpp"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <cstdint>
#include <stdio.h>

using Ransom::IntroResult;

/**
 * The animation lasts for 1000 milliseconds, the first phase takes
 * ~220 milliseconds
 */
IntroResult Ransom::drawIntro(Point2<int> screenDims, const char* img) {
    // This is the resolution of the image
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

    SDL_Window* window{SDL_CreateWindowWithProperties(props)};
    if (!window) {
        SDL_Log("ERROR: Failed to create still face window: %s",
                SDL_GetError());
        return IntroResult::Error;
    }
    SDL_Renderer* renderer{SDL_CreateRenderer(window, NULL)};
    if (!renderer) {
        SDL_Log("ERROR: Failed to create still face renderer: %s",
                SDL_GetError());
        SDL_DestroyWindow(window);
        return IntroResult::Error;
    }
    SDL_Texture* texture{IMG_LoadTexture(renderer, img)};
    if (!texture) {
        SDL_Log("ERROR: Failed to load still face image: %s", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        return IntroResult::Error;
    }
    // Need very sharp pixelated face
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    SDL_RaiseWindow(window);

    std::uint64_t start{SDL_GetTicks()};
    bool centered{};
    bool freeze{};
    float mouseX, mouseY;
    IntroResult triggered{IntroResult::NoMoved};

    while (start + 1000 > SDL_GetTicks()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Don't detect until stop sign
            if (start + 300 < SDL_GetTicks() &&
                (event.type == SDL_EVENT_KEY_DOWN ||
                 event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                 event.type == SDL_EVENT_MOUSE_WHEEL ||
                 event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
                triggered = IntroResult::Moved;
        }
        float currX, currY;
        SDL_GetGlobalMouseState(&currX, &currY);
        if (freeze && (currX != mouseX || currY != mouseY))
            triggered = IntroResult::Moved;
        SDL_GetGlobalMouseState(&mouseX, &mouseY);

        // Last chance to look at me.
        SDL_RaiseWindow(window);
        if (!centered && start + 220 < SDL_GetTicks()) {
            SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED,
                                  SDL_WINDOWPOS_CENTERED);
            centered = true;
        }
        if (!freeze && start + 300 < SDL_GetTicks()) {
            SDL_GetGlobalMouseState(&mouseX, &mouseY);
            freeze = true;
        }
        // Transparent background
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
        SDL_RenderClear(renderer);
        // nullptr, nullptr = Fill the window with the whole image
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    return triggered;
}
