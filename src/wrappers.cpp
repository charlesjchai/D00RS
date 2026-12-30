#include "wrappers.hpp"
#include <SDL3/SDL.h>

Ransom::Sound::Sound(const std::string& path) {
    SDL_AudioSpec spec;
    if (!SDL_LoadWAV(path.data(), &spec, &data, &audioLen))
        throw std::runtime_error(SDL_GetError());
    stream.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                           &spec, nullptr, nullptr));
    bool status = stream &&
                  SDL_PutAudioStreamData(stream.get(), data,
                                         static_cast<int>(audioLen)) &&
                  SDL_FlushAudioStream(stream.get()) &&
                  SDL_ResumeAudioStreamDevice(stream.get());
    SDL_free(data);
    if (!status) {
        throw std::runtime_error(SDL_GetError());
    }
}
Ransom::Sound::Sound(SDL_AudioStream* stream, std::uint8_t* data,
                     std::uint32_t audioLen)
    : stream(stream), data(data), audioLen(audioLen) {}

bool Ransom::Sound::pause() { return SDL_PauseAudioStreamDevice(stream.get()); }
bool Ransom::Sound::resume() {
    return SDL_ResumeAudioStreamDevice(stream.get());
}

const SDL_AudioStream* Ransom::Sound::getStream() const { return stream.get(); }
const std::uint8_t* Ransom::Sound::getData() const { return data; }
std::uint32_t Ransom::Sound::getLen() const { return audioLen; }
void Ransom::Sound::setStream(SDL_AudioStream* stream) {
    this->stream.reset(stream);
}
void Ransom::Sound::setData(std::uint8_t* data) { this->data = data; }
void Ransom::Sound::setLen(std::uint32_t len) { audioLen = len; }
