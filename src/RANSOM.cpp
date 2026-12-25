#include "RANSOM.hpp"
#include "point-color.hpp"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

int A90::drawStillFace(const char* img) {
    // This is the resolution of the image
    constexpr Point IMG_SIZE{360, 360};
    SDL_Window* window;
    SDL_Renderer* renderer;
    if (!SDL_CreateWindowAndRenderer("", PointUnRAP(IMG_SIZE),
                                     SDL_WINDOW_TRANSPARENT |
                                         SDL_WINDOW_BORDERLESS,
                                     &window, &renderer)) {
        SDL_Log("Failed to draw still face: %s", SDL_GetError());
        return -1;
    }
    SDL_RaiseWindow(window);
    SDL_Texture* texture{IMG_LoadTexture(renderer, img)};
    // Need very sharp pixelated face
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);


    /* For some reason I have to do this on macOS, otherwise
       nothing appears and it exits */
    SDL_Event event;
    while (SDL_PollEvent(&event));

    // Transparent background
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    // nullptr, nullptr = Fill the window with the whole image
    SDL_RenderTexture(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
    SDL_Delay(500);

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    return 0;
}
