#ifndef SOUND_HPP
#define SOUND_HPP

#include <SDL3/SDL_audio.h>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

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

    const SDL_AudioStream* getStream() const;
    const std::uint8_t* getData() const;
    std::uint32_t getLen() const;
    void setStream(SDL_AudioStream* stream);
    void setData(std::uint8_t* data);
    void setLen(std::uint32_t len);
};

#endif