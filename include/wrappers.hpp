#ifndef SOUND_HPP
#define SOUND_HPP

#include <SDL3/SDL.h>
#include <cstdint>
#include <memory>
#include <string>

namespace Ransom {
struct StreamDeleter {
    constexpr void operator()(SDL_AudioStream* stream) const {
        SDL_DestroyAudioStream(stream);
    }
};

class Sound {
    std::unique_ptr<SDL_AudioStream, StreamDeleter> stream;
    std::uint8_t* data;
    std::uint32_t audioLen;

  public:
    Sound() = default;
    explicit Sound(const std::string& path);
    explicit Sound(SDL_AudioStream* stream, std::uint8_t* data,
                   std::uint32_t audioLen);

    bool pause();
    bool resume();

    [[nodiscard]] const SDL_AudioStream* getStream() const;
    [[nodiscard]] const std::uint8_t* getData() const;
    [[nodiscard]] std::uint32_t getLen() const;
    void setStream(SDL_AudioStream* stream);
    void setData(std::uint8_t* data);
    void setLen(std::uint32_t len);
};

struct WindowDeleter {
    constexpr void operator()(SDL_Window* window) const {
        SDL_DestroyWindow(window);
    }
};

struct RendererDeleter {
    constexpr void operator()(SDL_Renderer* renderer) const {
        SDL_DestroyRenderer(renderer);
    }
};

struct TextureDeleter {
    constexpr void operator()(SDL_Texture* texture) const {
        SDL_DestroyTexture(texture);
    }
};
using StreamPtr = std::unique_ptr<SDL_AudioStream, Ransom::StreamDeleter>;
using WindowPtr = std::unique_ptr<SDL_Window, Ransom::WindowDeleter>;
using RendererPtr = std::unique_ptr<SDL_Renderer, Ransom::RendererDeleter>;
using TexturePtr = std::unique_ptr<SDL_Texture, Ransom::TextureDeleter>;
} // namespace Ransom

#endif