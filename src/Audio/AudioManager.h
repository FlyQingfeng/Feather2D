//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIO_AUDIOMANAGER_H
#define SUPERMARIO_AUDIOMANAGER_H


#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>
#include <string>
#include <unordered_map>
#include "FeatherTypes.h"

namespace Feather2D {

    class AudioManager {
    public:
        static AudioManager& Instance();

        void Initialize();
        void Shutdown();

        void LoadSound(const std::string& name, const std::string& path);
        // Mono signed 16-bit PCM. The audio thread owns the samples until upload.
        void LoadPcm16(const std::string &name, std::vector<short> samples, unsigned sampleRate);
        void PlaySound(const std::string& name);
        void StopSound(const std::string& name);

        void LoadMusic(const std::string& path);
        void PlayMusic();
        void StopMusic();

        // 音量控制
        void SetMasterVolume(float vol);
        void SetMusicVolume(float vol);
        void SetSFXVolume(float vol);

        float GetMasterVolume() const { return masterVolume; }
        void ToggleMute();
        bool IsMuted() const { return isMuted; }

    private:
        AudioManager();
        ~AudioManager();

        void UpdateAllVolumes();
        void storeSound(const std::string &name, Sound sound);
        void enqueue(std::function<void()> command);
        void run();

        // 主线程提交命令。设备、音频流和音效只由音频线程访问。
        std::thread worker;
        std::mutex mutex;
        std::condition_variable wake;
        std::vector<std::function<void()>> pending;
        bool stopping = false;
        float playbackMusicVolume = .45f;
        float playbackSfxVolume = .8f;

        std::unordered_map<std::string, Sound> sounds;
        Music currentMusic;

        float masterVolume;
        float musicVolume;
        float sfxVolume;
        bool isMuted;
    };

} // namespace Feather2D

#endif //SUPERMARIO_AUDIOMANAGER_H
