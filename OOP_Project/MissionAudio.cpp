#define NOMINMAX
#include "MissionAudio.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#pragma comment(lib, "winmm.lib")

namespace
{
using Bin = std::complex<float>;
constexpr int N = 512;
using Bins = std::array<Bin, N>;
void transform(Bins &bins, bool inverse)
{
    for (int i = 1, j = 0; i < N; ++i)
    {
        int bit = N >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        if (i < (j ^= bit))
            std::swap(bins[i], bins[j]);
    }
    for (int length = 2; length <= N; length *= 2)
    {
        Bin root = std::polar(1.f, (inverse ? 2.f : -2.f) * std::numbers::pi_v<float> / length);
        for (int i = 0; i < N; i += length)
        {
            Bin factor = 1;
            for (int j = 0; j < length / 2; ++j)
            {
                auto even = bins[i + j], odd = bins[i + j + length / 2] * factor;
                bins[i + j] = even + odd;
                bins[i + j + length / 2] = even - odd;
                factor *= root;
            }
        }
    }
    if (inverse)
        for (auto &bin : bins)
            bin /= N;
}
} // namespace

void missionAudio::lowPass(sf::Int16 *samples, size_t count, unsigned channels, unsigned rate)
{
    if (!channels || !rate)
        return;
    for (unsigned ch = 0; ch < channels; ++ch)
        for (size_t pos = ch; pos < count; pos += N * channels)
        {
            Bins bins{};
            for (int j = 0; j < N && pos + j * channels < count; ++j)
                bins[j] = float(samples[pos + j * channels]);
            transform(bins, false);
            for (int i = 1; i < N; ++i)
            {
                float hz = float(std::min(i, N - i)) * rate / N;
                bins[i] *= std::clamp((1400.f - hz) / 600.f, 0.f, 1.f);
            }
            transform(bins, true);
            for (int j = 0; j < N && pos + j * channels < count; ++j)
                samples[pos + j * channels] = sf::Int16(std::clamp(bins[j].real(), -32768.f, 32767.f));
        }
}
std::vector<missionAudio::VoiceFrame> missionAudio::fingerprint(const std::vector<sf::Int16> &samples,
                                                                unsigned rate)
{
    std::vector<VoiceFrame> frames;
    if (!rate || samples.empty())
        return frames;
    const size_t count = samples.size() * 16000ull / rate;
    for (size_t start = 0; start + N <= count; start += N / 2)
    {
        Bins bins{};
        float energy = 0;
        for (unsigned j = 0; j < N; ++j)
        {
            const float sample = samples[(start + j) * rate / 16000] / 32768.f;
            energy += sample * sample;
            bins[j] = sample * (.5f - .5f * std::cos(2 * std::numbers::pi_v<float> * j / (N - 1)));
        }
        VoiceFrame frame{};
        if (energy / N > 0.00005f)
        {
            transform(bins, false);
            for (int j = 2; j < N / 2; ++j)
            {
                int band = std::min(23, int(std::log2(float(j) / 2.f) * 3.5f));
                frame[band] += std::norm(bins[j]);
            }
            float norm = 0;
            for (auto &f : frame)
            {
                f = std::log1p(f);
                norm += f * f;
            }
            if (norm > 0)
                for (auto &f : frame)
                    f /= std::sqrt(norm);
        }
        frames.push_back(frame);
    }
    auto voiced = [](const VoiceFrame &f)
    { return std::any_of(f.begin(), f.end(), [](float x) { return x > 0; }); };
    auto first = std::find_if(frames.begin(), frames.end(), voiced);
    if (first == frames.end())
        return {};
    auto last = std::find_if(frames.rbegin(), frames.rend(), voiced).base();
    return {first, last};
}
float missionAudio::similarity(const std::vector<VoiceFrame> &ref, const std::vector<VoiceFrame> &in)
{
    if (ref.size() < 4 || in.size() < ref.size() / 2 || in.size() > ref.size() * 2)
        return 0;
    float dot = 0;
    for (size_t i = 0; i < ref.size(); ++i)
    {
        const auto &f = in[i * in.size() / ref.size()];
        for (int j = 0; j < 24; ++j)
            dot += ref[i][j] * f[j];
    }
    return dot / ref.size();
}
bool MissionMusic::openFromFile(const std::string &path)
{
    stop();
    if (!input.openFromFile(path))
        return false;
    initialize(input.getChannelCount(), input.getSampleRate());
    return true;
}
bool MissionMusic::onGetData(Chunk &data)
{
    auto count = input.read(buffer.data(), buffer.size());
    if (underwater.load())
        missionAudio::lowPass(buffer.data(), size_t(count), getChannelCount(), getSampleRate());
    data.samples = buffer.data();
    data.sampleCount = size_t(count);
    return count == buffer.size();
}
void MissionMusic::onSeek(sf::Time offset)
{
    input.seek(offset);
}

struct VoiceStart::Device
{
    HWAVEIN mic = nullptr;
    std::array<std::array<short, 2048>, 4> blocks{};
    std::array<WAVEHDR, 4> headers{};
    missionAudio::VoiceInput input;
    std::vector<missionAudio::VoiceFrame> reference;
    unsigned next = 0;
    ~Device()
    {
        if (!mic)
            return;
        waveInReset(mic);
        for (auto &h : headers)
            if (h.dwFlags & WHDR_PREPARED)
                waveInUnprepareHeader(mic, &h, sizeof h);
        waveInClose(mic);
    }
};
VoiceStart::VoiceStart() = default;
VoiceStart::~VoiceStart() = default;
void VoiceStart::stop()
{
    device.reset();
}
bool VoiceStart::listen(const std::string &path)
{
    stop();
    loadedReference = false;
    sf::SoundBuffer audio;
    if (!audio.loadFromFile(path) || !audio.getChannelCount())
        return false;
    std::vector<sf::Int16> mono;
    for (size_t i = 0; i < audio.getSampleCount(); i += audio.getChannelCount())
        mono.push_back(audio.getSamples()[i]);
    auto d = std::make_unique<Device>();
    d->reference = missionAudio::fingerprint(mono, audio.getSampleRate());
    if (d->reference.empty())
        return false;
    loadedReference = true;
    WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, 16000, 32000, 2, 16, 0};
    if (waveInOpen(&d->mic, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
        return false;
    for (size_t i = 0; i < d->blocks.size(); ++i)
    {
        auto &h = d->headers[i];
        h.lpData = reinterpret_cast<char *>(d->blocks[i].data());
        h.dwBufferLength = sizeof(d->blocks[i]);
        if (waveInPrepareHeader(d->mic, &h, sizeof h) != MMSYSERR_NOERROR ||
            waveInAddBuffer(d->mic, &h, sizeof h) != MMSYSERR_NOERROR)
            return false;
    }
    if (waveInStart(d->mic) != MMSYSERR_NOERROR)
        return false;
    device = std::move(d);
    return true;
}
float VoiceStart::inputLevel() const
{
    return device ? device->input.inputLevel() : 0.f;
}

bool missionAudio::VoiceInput::accept(const sf::Int16* samples, size_t count, const std::vector<VoiceFrame>& reference)
{
    if (!count) return false;
    double energy = 0;
    for (size_t i = 0; i < count; ++i)
        energy += double(samples[i]) * samples[i];
    const float rms = float(std::sqrt(energy / count));
    level = std::min(1.f, rms / 4000.f);
    const bool voiced = rms > 212.f;
    if (!voiced && phrase.empty()) return false;
    phrase.insert(phrase.end(), samples, samples + count);
    quietSamples = voiced ? 0 : quietSamples + count;
    if (quietSamples < 4096 && phrase.size() < 64000) return false;
    const float score = similarity(reference, fingerprint(phrase, 16000));
    phrase.clear();
    quietSamples = 0;
    return score >= .40f;
}

bool VoiceStart::detected()
{
    if (!device)
        return false;
    for (size_t n = 0; n < device->headers.size(); ++n)
    {
        unsigned i = device->next;
        auto &h = device->headers[i];
        if (!(h.dwFlags & WHDR_DONE))
            break;
        device->next = (i + 1) % 4;
        size_t count = h.dwBytesRecorded / sizeof(short);
        auto &samples = device->blocks[i];
        if (device->input.accept(samples.data(), count, device->reference)) {
            stop();
            return true;
        }
        h.dwBytesRecorded = 0;
        if (waveInAddBuffer(device->mic, &h, sizeof h) != MMSYSERR_NOERROR) {
            stop();
            return false;
        }
    }
    return false;
}

void MissionSounds::init()
{
    // Pitch sweep, noise mix, length and decay for each arcade voice.
    struct Tone { float start, end, noise, seconds, decay; };
    static constexpr Tone tones[] = {
        {530,80,.55f,.13f,6}, {320,95,.76f,.08f,5}, {120,45,.65f,.32f,3},
        {210,55,.94f,.23f,2}, {1750,220,.03f,.31f,3}, {860,90,.75f,.09f,4},
        {690,135,.36f,.12f,5}, {260,75,.68f,.14f,6}, {1350,430,.78f,.09f,5},
        {105,32,.87f,.52f,4}, {380,120,.32f,.13f,4}, {290,42,.48f,.35f,3},
        {510,160,.27f,.19f,3}, {370,48,.28f,.56f,2}, {155,540,.08f,.16f,3},
        {160,50,.73f,.16f,5}, {175,65,.8f,.075f,5}, {620,170,.65f,.065f,6},
        {460,95,.94f,.15f,4}, {42,42,.995f,1.f,0}, {75,75,.09f,1.f,0}, {840,180,.77f,.13f,5},
        {560,1120,.02f,.15f,3}, {440,1320,.01f,.38f,2}
    };
    static_assert(std::size(tones) == CueCount);
    constexpr unsigned rate = 22050;
    unsigned random = 803;
    for (size_t i=0; i<CueCount; ++i) {
        const auto t = tones[i];
        std::vector<sf::Int16> samples(size_t(t.seconds*rate));
        double phase=0;
        float noise=0;
        for (size_t j=0; j<samples.size(); ++j) {
            const float f=float(j)/samples.size();
            random = 1664525u*random+1013904223u;
            noise = .35f*noise+.65f*(float(random>>16)/32768.f-1.f);
            phase += 2*std::numbers::pi*(t.start+(t.end-t.start)*f)/rate;
            const float wave=float(std::sin(phase)+.22*std::sin(phase*3))/1.22f;
            const float edge = std::min({1.f,float(j)/24,float(samples.size()-1-j)/48});
            samples[j]=sf::Int16(22500*edge*std::exp(-t.decay*f)*(wave*(1-t.noise)+noise*t.noise));
        }
        buffers[2*i].loadFromSamples(samples.data(),samples.size(),1,rate);
        missionAudio::lowPass(samples.data(),samples.size(),1,rate);
        buffers[2*i+1].loadFromSamples(samples.data(),samples.size(),1,rate);
    }
}
void MissionSounds::ambient(unsigned index, SoundCue cue, bool active, bool wet)
{
    auto& voice=loops[index];
    if (!active) { if (voice.getStatus()!=sf::Sound::Stopped) voice.stop(); return; }
    auto& buffer=buffers[2*size_t(cue)+wet];
    if (voice.getBuffer()!=&buffer) { voice.setBuffer(buffer); voice.setLoop(true); }
    voice.setVolume(volume*(cue==SoundCue::Rain ? .19f : .12f));
    if (voice.getStatus()!=sf::Sound::Playing) voice.play();
}
void MissionSounds::pause()
{
    for(auto& sound:loops) if(sound.getStatus()==sf::Sound::Playing) sound.pause();
}
int MissionSounds::cycleVolume()
{
    volume=(volume+25)%125;
    if (!volume) for(auto& voice:voices) voice.stop();
    return volume;
}
void MissionSounds::update(float dt, const SoundEvents& events, bool wet, bool rain, bool flying)
{
    ambient(0,SoundCue::Rain,rain && volume,wet);
    ambient(1,SoundCue::Engine,flying && volume,wet);
    for(size_t i=0; i<CueCount; ++i) {
        if (i==size_t(SoundCue::Rain) || i==size_t(SoundCue::Engine)) continue;
        cooldown[i]=std::max(0.f,cooldown[i]-dt);
        if (!events[i] || cooldown[i]>0 || !volume) continue;
        const auto cue=SoundCue(i);
        const bool loud=cue==SoundCue::Explosion || cue==SoundCue::PlayerDown;
        cooldown[i]=cue==SoundCue::Impact || cue==SoundCue::EnemyHurt ? .12f : .055f;
        auto& voice=voices[next++%voices.size()];
        voice.stop(); voice.setBuffer(buffers[i*2+wet]);
        voice.setVolume(volume*(loud ? .5f : .32f));
        voice.play();
    }
}
