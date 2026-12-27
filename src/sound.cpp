#include "sound.hpp"

void StreamDeleter::operator()(SDL_AudioStream* s) const {
    SDL_DestroyAudioStream(s);
}
Sound::Sound(const std::string& path) {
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
Sound::Sound(SDL_AudioStream* stream, std::uint8_t* data,
             std::uint32_t audioLen)
    : stream(stream), data(data), audioLen(audioLen) {}

bool Sound::play() { return SDL_ResumeAudioStreamDevice(stream.get()); }
bool Sound::pause() { return SDL_PauseAudioStreamDevice(stream.get()); }

const SDL_AudioStream* Sound::getStream() const { return stream.get(); }
const std::uint8_t* Sound::getData() const { return data; }
std::uint32_t Sound::getLen() const { return audioLen; }
void Sound::setStream(SDL_AudioStream* stream) { this->stream.reset(stream); }
void Sound::setData(std::uint8_t* data) { this->data = data; }
void Sound::setLen(std::uint32_t len) { audioLen = len; }