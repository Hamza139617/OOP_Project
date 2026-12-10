#pragma once
#include <SFML/Audio.hpp>
#include <array>
#include <atomic>
#include <memory>

namespace missionAudio
{
void lowPass(sf::Int16 *samples, size_t count, unsigned channels, unsigned sampleRate);
using VoiceFrame = std::array<float, 24>;
std::vector<VoiceFrame> fingerprint(const std::vector<sf::Int16> &samples, unsigned rate);
float similarity(const std::vector<VoiceFrame> &reference, const std::vector<VoiceFrame> &input);
} // namespace missionAudio

class MissionMusic : public sf::SoundStream
{
    sf::InputSoundFile input;
    std::array<sf::Int16, 8192> buffer{};
    std::atomic<bool> underwater = false;
    bool onGetData(Chunk &data) override;
    void onSeek(sf::Time offset) override;

  public:
    ~MissionMusic()
    {
        stop();
    }
    bool openFromFile(const std::string &path);
    void setUnderwater(bool value)
    {
        underwater.store(value);
    }
};

class MissionSounds
{
    std::array<sf::SoundBuffer, 4> buffers;
    std::array<sf::Sound, 8> voices;
    unsigned next = 0;

  public:
    void init();
    void play(bool blast, bool underwater);
};

class VoiceStart
{
    struct Device;
    std::unique_ptr<Device> device;

  public:
    VoiceStart();
    ~VoiceStart();
    bool listen(const std::string &reference);
    bool detected();
    void stop();
};
