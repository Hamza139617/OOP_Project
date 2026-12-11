#pragma once
#include <SFML/Audio.hpp>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include <bitset>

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

enum class SoundCue {
    Pistol, MachineGun, Rocket, Flame, Laser, Blade, FlyerGun, EnemyGun, Impact, Explosion,
    EnemyHurt, EnemyDown, PlayerHurt, PlayerDown, Jump, Land, SoilStep, RockStep, WaterStep,
    Rain, Engine, Count
};
constexpr size_t CueCount = static_cast<size_t>(SoundCue::Count);
using SoundEvents = std::bitset<CueCount>;
class MissionSounds
{
    friend struct MissionScenarios;
    std::array<sf::SoundBuffer, CueCount*2> buffers;
    std::array<sf::Sound, 12> voices;
    std::array<sf::Sound, 2> loops;
    std::array<float,CueCount> cooldown{};
    unsigned next = 0;
    int volume = 75;
    void ambient(unsigned index, SoundCue cue, bool active, bool wet);
public:
    void init();
    void update(float dt, const SoundEvents& events, bool underwater, bool rain, bool flying);
    void pause();
    int cycleVolume();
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
