#include "AudioManager.h"
#include "raylib.h"
#include <algorithm>
#include <chrono>
#include <cstdio>

namespace Feather2D {
AudioManager &AudioManager::Instance() {
    static AudioManager instance;
    return instance;
}

AudioManager::AudioManager()
    : currentMusic{}, masterVolume(.65f), musicVolume(.45f), sfxVolume(.8f), isMuted(false) {}
AudioManager::~AudioManager() { Shutdown(); }

void AudioManager::Initialize() {
    if (worker.joinable())
        return;
    stopping = false;
    worker = std::thread(&AudioManager::run, this);
    UpdateAllVolumes();
}

void AudioManager::Shutdown() {
    if (!worker.joinable())
        return;
    {
        std::lock_guard<std::mutex> lock(mutex);
        stopping = true;
        pending.clear();
    }
    wake.notify_one();
    worker.join();
}

void AudioManager::enqueue(std::function<void()> command) {
    if (!worker.joinable())
        return;
    {
        std::lock_guard<std::mutex> lock(mutex);
        pending.push_back(std::move(command));
    }
    wake.notify_one();
}

void AudioManager::run() {
    using namespace std::chrono_literals;
    InitAudioDevice();
    const bool ready = IsAudioDeviceReady();
    std::vector<std::function<void()>> batch;
    for (;;) {
        const bool streaming = currentMusic.stream.buffer && IsMusicStreamPlaying(currentMusic);
        {
            std::unique_lock<std::mutex> lock(mutex);
            auto hasWork = [this] { return stopping || !pending.empty(); };
            if (streaming)
                wake.wait_for(lock, 8ms, hasWork);
            else
                wake.wait(lock, hasWork);
            if (stopping)
                break;
            batch.swap(pending);
        }

        // 解码、播放以及音频驱动调用不能占用命令队列锁。
#ifdef FEATHER2D_DEBUG
        auto start = std::chrono::steady_clock::now();
#endif
        if (ready) {
            for (auto &command : batch)
                command();
            if (currentMusic.stream.buffer && IsMusicStreamPlaying(currentMusic))
                UpdateMusicStream(currentMusic);
        }
#ifdef FEATHER2D_DEBUG
        auto elapsed = std::chrono::steady_clock::now() - start;
        if (elapsed > 50ms)
            std::fprintf(stderr, "音频线程耗时 %.1f ms（含 %zu 条命令）\n",
                         std::chrono::duration<double, std::milli>(elapsed).count(), batch.size());
#endif
        batch.clear();
    }
    if (!ready)
        return;
    for (auto &entry : sounds)
        UnloadSound(entry.second);
    sounds.clear();
    if (currentMusic.stream.buffer)
        UnloadMusicStream(currentMusic);
    currentMusic = {};
    CloseAudioDevice();
}

void AudioManager::storeSound(const std::string &name, Sound sound) {
    if (!sound.stream.buffer)
        return;
    if (sounds.count(name))
        UnloadSound(sounds.at(name));
    sounds[name] = sound;
    SetSoundVolume(sound, playbackSfxVolume);
}
void AudioManager::LoadSound(const std::string &name, const std::string &path) {
    enqueue([this, name, path] { storeSound(name, ::LoadSound(path.c_str())); });
}
void AudioManager::LoadPcm16(const std::string &name, std::vector<short> samples, unsigned sampleRate) {
    if (samples.empty() || !sampleRate)
        return;
    enqueue([this, name, samples = std::move(samples), sampleRate]() mutable {
        Wave wave{static_cast<unsigned>(samples.size()), sampleRate, 16, 1, samples.data()};
        storeSound(name, ::LoadSoundFromWave(wave));
    });
}
void AudioManager::PlaySound(const std::string &name) {
    enqueue([this, name] {
        if (sounds.count(name))
            ::PlaySound(sounds.at(name));
    });
}
void AudioManager::StopSound(const std::string &name) {
    enqueue([this, name] {
        if (sounds.count(name))
            ::StopSound(sounds.at(name));
    });
}
void AudioManager::LoadMusic(const std::string &path) {
    enqueue([this, path] {
        if (currentMusic.stream.buffer)
            UnloadMusicStream(currentMusic);
        currentMusic = LoadMusicStream(path.c_str());
        currentMusic.looping = true;
        if (currentMusic.stream.buffer)
            ::SetMusicVolume(currentMusic, playbackMusicVolume);
    });
}
void AudioManager::PlayMusic() {
    enqueue([this] {
        if (currentMusic.stream.buffer)
            PlayMusicStream(currentMusic);
    });
}
void AudioManager::StopMusic() {
    enqueue([this] {
        if (currentMusic.stream.buffer)
            StopMusicStream(currentMusic);
    });
}
void AudioManager::SetMasterVolume(float v) {
    masterVolume = std::clamp(v, 0.f, 1.f);
    UpdateAllVolumes();
}
void AudioManager::SetMusicVolume(float v) {
    musicVolume = std::clamp(v, 0.f, 1.f);
    UpdateAllVolumes();
}
void AudioManager::SetSFXVolume(float v) {
    sfxVolume = std::clamp(v, 0.f, 1.f);
    UpdateAllVolumes();
}
void AudioManager::ToggleMute() {
    isMuted = !isMuted;
    UpdateAllVolumes();
}
void AudioManager::UpdateAllVolumes() {
    enqueue([this, master = isMuted ? 0.f : masterVolume, music = musicVolume, sfx = sfxVolume] {
        playbackMusicVolume = music;
        playbackSfxVolume = sfx;
        ::SetMasterVolume(master);
        if (currentMusic.stream.buffer)
            ::SetMusicVolume(currentMusic, music);
        for (auto &entry : sounds)
            SetSoundVolume(entry.second, sfx);
    });
}
} // namespace Feather2D
