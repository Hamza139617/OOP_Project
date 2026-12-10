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
    std::vector<sf::Int16> recording;
    std::vector<missionAudio::VoiceFrame> reference;
    int quiet = 0;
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
        double energy = 0;
        for (size_t k = 0; k < count; ++k)
            energy += double(samples[k]) * samples[k];
        bool voiced = count && energy / count > 45000;
        if (voiced || !device->recording.empty())
            device->recording.insert(device->recording.end(), samples.begin(), samples.begin() + count);
        device->quiet = voiced ? 0 : device->quiet + 1;
        if (!device->recording.empty() && (device->quiet >= 2 || device->recording.size() >= 64000))
        {
            const float match = missionAudio::similarity(device->reference,
                                                         missionAudio::fingerprint(device->recording, 16000));
            device->recording.clear();
            if (match >= .40f)
            {
                stop();
                return true;
            }
        }
        h.dwBytesRecorded = 0;
        waveInAddBuffer(device->mic, &h, sizeof h);
    }
    return false;
}

void MissionSounds::init()
{
    unsigned noise = 803;
    for (int kind = 0; kind < 2; ++kind)
    {
        const size_t count = kind ? 12288 : 2048;
        std::vector<sf::Int16> samples(count);
        for (size_t i = 0; i < count; ++i)
        {
            noise = 1664525u * noise + 1013904223u;
            float t = float(i) / 44100, frac = float(i) / count;
            float wave = .6f * std::sin(t * (kind ? 350.f : 1350.f) * (1 - .5f * frac)) +
                         float(int(noise >> 16) - 32768) / 65536.f;
            samples[i] = sf::Int16(15500.f * wave * std::exp(-frac * (kind ? 5.f : 8.f)));
        }
        buffers[kind * 2].loadFromSamples(samples.data(), samples.size(), 1, 44100);
        missionAudio::lowPass(samples.data(), samples.size(), 1, 44100);
        buffers[kind * 2 + 1].loadFromSamples(samples.data(), samples.size(), 1, 44100);
    }
}
void MissionSounds::play(bool blast, bool underwater)
{
    auto &voice = voices[next++ % voices.size()];
    voice.setBuffer(buffers[int(blast) * 2 + int(underwater)]);
    voice.setVolume(blast ? 28.f : 16.f);
    voice.play();
}
