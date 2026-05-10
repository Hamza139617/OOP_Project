#pragma once
#include"Constants.h"
#include<iostream>


class VoiceDetector
{
	MicInput mic;
	FFT fft;
	Spectrum refSpec;
	Spectrum liveSpec;
	AudioBuffer liveBuf;

	VoiceDetector(const VoiceDetector& v);
	VoiceDetector& operator=(const VoiceDetector&);
public:
	bool triggered;
	bool listening;
	int window;
	float threshold;
	VoiceDetector():triggered(false),listening(false),window(2048),threshold(0.40f)
	{
		liveBuf.allocate(LIVE_BUF_CAP, 44100);
	}
	~VoiceDetector()
	{
		mic.stop();
		mic.close();
	}

	bool loadReference(const char* path)
	{
		AudioFile af;
		copyStr(af.path, path, 255);

		AudioBuffer refBuf;
		if (!af.load(&refBuf))
		{
			std::cout << "Couldn't load " << path << std::endl;
			return false;
		}
		fft.init(window);
		int bins = window / 2 + 1;
		refSpec.allocate(bins, refBuf.dataRate);
		for (int i = 0; i < bins; i++)
		{
			refSpec.magnitudes[i] = 0.0f;
		}

		int hop = window / 2;
		int frames = 0;
		Spectrum temp;
		temp.allocate(bins, refBuf.dataRate);
		for (int i = 0; i + window <= refBuf.count; i+=hop)
		{
			fft.process(&refBuf, i);
			temp.buildFrom(&fft);
			for (int j = 0; j < bins; j++)
			{
				refSpec.magnitudes[j] += temp.magnitudes[j];
			}
			frames++;
		}
		if (frames > 0)
		{
			float inv = 1.0f / frames;
			for (int j = 0; j < bins; j++)
			{
				refSpec.magnitudes[j] *= inv;
			}
		}
		return true;
	}
	void startListening()
	{
		if (listening)return; //already listening

		if (!mic.open(44100))return;
		mic.start();
		liveBuf.reset();
		triggered = false;
		listening = true;

	}
	void stopListening()
	{
		mic.stop();
		mic.close();
		listening = false;
	}

	bool update()
	{
		if (!listening || triggered)return triggered;
		mic.flush(&liveBuf);

		if (liveBuf.count < window)return false;

		int offset = liveBuf.count - window;
		if (offset < 0)offset = 0;

		buildSpectrum(liveBuf, liveSpec);
		float sim = getSimilarity();
		if (sim >= threshold)
		{
			triggered = true;
			stopListening();

		}

		if (liveBuf.count > LIVE_BUF_CAP - window)
		{
			int keep = liveBuf.count - window;
			copyStr(liveBuf.data, liveBuf.data + window, sizeof(float) * keep);
			liveBuf.count = keep;
		}
		return triggered;
	}
	bool isTriggered()const { return triggered; }
	void buildSpectrum(const AudioBuffer* buf, Spectrum* dest)
	{
		if (!buf || !dest)return;
		int bins = window / 2 + 1;
		if (dest->count != bins)
			dest->allocate(bins, buf->dataRate);
		for (int i = 0; i < bins; i++)
		{
			dest->magnitudes[i] = 0;
		}
		int hop = window / 2;
		int frames = 0;
		Spectrum temp;
		temp.allocate(bins, buf->dataRate);
		int stOffset = buf->count - window * 2;
		if (stOffset < 0)stOffset = 0;
		for (int i = stOffset; i + window <= buf->count; i+=hop)
		{
			fft.process(buf, i);
			temp.buildFrom(&fft);
			for (int j = 0; j < bins; j++)
			{
				dest->magnitudes[j] += temp.magnitudes[j];
			}
			frames++;
		}
		if (frames > 0)
		{
			float inv = 1.0f / frames;
			for (int i = 0; i < bins; i++)
			{
				dest->magnitudes[i] *= inv;
			}
		}
	}
	float getSimilarity()
	{
		float dot = dotP();
		float normR = refSpec.getNorm();
		float normL = liveSpec.getNorm();
		if (normR < 1e-9f || normL < 1e-9f)return 0.f;
		return dot / (normL * normR);
	}
	float dotP()const
	{
		int bins = refSpec.count < liveSpec.count ? refSpec.count : liveSpec.count;
		float sum = 0.f;
		for (int i = 0; i < bins; i++)

		{
			sum += refSpec.magnitudes[i] * liveSpec.magnitudes[i];


		}
		return sum;
	}

};