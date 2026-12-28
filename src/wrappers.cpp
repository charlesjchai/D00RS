#include "wrappers.hpp"
#include "SDL3/SDL_audio.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_video.h"

void Ransom::StreamDeleter::operator()(SDL_AudioStream* stream) const {
    SDL_DestroyAudioStream(stream);
}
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

bool Ransom::Sound::play() { return SDL_ResumeAudioStreamDevice(stream.get()); }
bool Ransom::Sound::pause() { return SDL_PauseAudioStreamDevice(stream.get()); }

const SDL_AudioStream* Ransom::Sound::getStream() const { return stream.get(); }
const std::uint8_t* Ransom::Sound::getData() const { return data; }
std::uint32_t Ransom::Sound::getLen() const { return audioLen; }
void Ransom::Sound::setStream(SDL_AudioStream* stream) {
    this->stream.reset(stream);
}
void Ransom::Sound::setData(std::uint8_t* data) { this->data = data; }
void Ransom::Sound::setLen(std::uint32_t len) { audioLen = len; }

void Ransom::WindowDeleter::operator()(SDL_Window* window) const {
    SDL_DestroyWindow(window);
}
void Ransom::RendererDeleter::operator()(SDL_Renderer* renderer) const {
    SDL_DestroyRenderer(renderer);
}
void Ransom::TextureDeleter::operator()(SDL_Texture* texture) const {
    SDL_DestroyTexture(texture);
}