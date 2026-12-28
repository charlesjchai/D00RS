#ifndef SOUND_HPP
#define SOUND_HPP

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_audio.h>
#include <cstdint>
#include <memory>
#include <string>

namespace Ransom {
struct StreamDeleter {
    void operator()(SDL_AudioStream* s) const;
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

    bool play();
    bool pause();

    [[nodiscard]] const SDL_AudioStream* getStream() const;
    [[nodiscard]] const std::uint8_t* getData() const;
    [[nodiscard]] std::uint32_t getLen() const;
    void setStream(SDL_AudioStream* stream);
    void setData(std::uint8_t* data);
    void setLen(std::uint32_t len);
};

struct WindowDeleter {
    void operator()(SDL_Window* stream) const;
};

struct RendererDeleter {
    void operator()(SDL_Renderer* renderer) const;
};

struct TextureDeleter {
    void operator()(SDL_Texture* texture) const;
};
using StreamPtr = std::unique_ptr<SDL_AudioStream, Ransom::StreamDeleter>;
using WindowPtr = std::unique_ptr<SDL_Window, Ransom::WindowDeleter>;
using RendererPtr = std::unique_ptr<SDL_Renderer, Ransom::RendererDeleter>;
using TexturePtr = std::unique_ptr<SDL_Texture, Ransom::TextureDeleter>;
} // namespace Ransom


#endif