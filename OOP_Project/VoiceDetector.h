#pragma once
#include"Constants.h"
#include<iostream>
#include"HelperMath.h"
#include"MemHelper.h"
#include<windows.h>
class Complex
{
public:
	double real, imag;
	Complex() :real(0), imag(0) {}
	Complex(double r, double i) :real(r), imag(i) {}
	Complex operator+(const Complex& other)const
	{
		return Complex(real + other.real, imag + other.imag);
	}
	Complex operator*(const Complex& other)const
	{
		//multiplication (vector)
		return Complex(real * other.real - imag * other.imag, real * other.imag + imag * other.real);
	}
	double magnitude()const
	{
		return sqrtD(real * real + imag * imag);
	}
};


class AudioBuffer
{
	public:
		float* data;
	int count;
	int capacity;
	AudioBuffer() :data(nullptr), count(0), capacity(0) {}
	~AudioBuffer()
	{
		delete[] data;
		data = nullptr;
	}
	void allocate(int cap)
	{
		delete[]data;
		data = new float[cap];
		capacity = cap;
		count = 0;
		zerofloats(data, capacity);
	}
	void reset() { count = 0; }
	float read(int i)const
	{
		if (i >= 0 && i < capacity)return data[i];
		return 0.f;
	}
	void normalize()
	{
		float peak = 0.f;
		for (int i = 0; i < count; i++)
		{
			float a = absD(data[i]);
			if (a > peak)peak = a;
		}
		if (peak > 0.0001f)
		{
			for (int i = 0; i < count; i++)
			{
				data[i] /= peak;
			}
		}
	}
	void slideWindow(int k)
	{
		if (k <= 0) 
		{
			count = 0;
			return;
		}
		if (k >= count)return;
		int start = count - k;
		floatmove(data, data + start, k);
		count = k;
	}

};

class FFT
{
	int windowSize;
	int* bitRev;
	Complex* twiddles;
	Complex* bins;
	bool ready;
	void precomputeBitRev()
	{
		int b = 0;
		int n = windowSize;
		while (n > 1)
		{
			b++;
			n >>= 1;
		}
		for (int i = 0; i < windowSize; i++)
		{
			int x = i;
			int rev = 0;
			for (int a = 0;a < b; a++)
			{
				rev = (rev << 1) | (x & 1);
				x >>= 1;
			}
			bitRev[i] = rev;
		}
	}
	void precomputeTwiddles()
	{
		
		for (int i = 0; i < windowSize/2; i++)
		{
			double  angle = -2.0 * VC_PI * i /(double) windowSize;
			twiddles[i] = Complex(cosD(angle), sinD(angle));
		}
	}
	void  applyHann(double* samples)
	{
		for (int i = 0; i < windowSize; i++)
		{
			double w = 0.5 * (1.0 - cosD(2 * VC_PI * i / (windowSize - 1)));
			samples[i] *= w;
		}
	}
	void runButterfly(Complex* x)
	{
		for (int len = 2; len <= windowSize; len<<=1)
		{
			int half=len/2;
			for (int i = 0; i < windowSize; i += len)
			{
				for (int j = 0; j < half; j++)
				{
					Complex t = twiddles[j * windowSize / len];
					Complex e = x[i + j];
					Complex o = t * x[i + j + half];
					x[i + j] = e + o;
					x[i + j + half] = Complex(e.real - o.real, e.imag - o.imag);
				}
			}
		}
	}

public:
	FFT() :windowSize(0), bitRev(nullptr), twiddles(nullptr), bins(nullptr), ready(false) {}
	~FFT()
	{
		delete[]bitRev;
		delete[] twiddles;
		delete[] bins;
	}
	void init(int s)
	{
		windowSize = s;
		bitRev = new int[windowSize];
		twiddles = new Complex[windowSize / 2];
		bins = new Complex[windowSize];
		precomputeBitRev();
		precomputeTwiddles();
		ready = true;
	}
	void process(const AudioBuffer* buf, int offset)
	{
		if (!ready || !buf)return;

		double* samples = new double[windowSize];
		for (int i = 0; i < windowSize; i++)
		{
			int indx = offset + i;
			samples[i] = (indx < buf->count) ? (double)buf->data[indx] : 0;

		}
		applyHann(samples);
		for (int i = 0; i < windowSize; i++)
		{
			bins[i] = Complex(samples[bitRev[i]], 0);

		}
		delete[]samples;
		runButterfly(bins);
	}

	const Complex* getBins()const { return bins; }
	int  getSize()const { return windowSize; }
	bool isReady()const { return ready; }
};

class Spectrum
{
public:
	float* magnitudes;
	int count;
	Spectrum() :magnitudes(nullptr), count(0) {}
	~Spectrum()
	{
		delete[]magnitudes;
		magnitudes = nullptr;
	}
	void allocate(int n)
	{
		delete[]magnitudes;
		magnitudes = new float[n];
		count = n;
		zerofloats(magnitudes, count);
	}

	void buildFrom(const FFT& fft)
	{
		if (count != fft.getSize() / 2)
			allocate(fft.getSize() / 2);
		const Complex* bins = fft.getBins();
		for (int i = 0; i < count; i++)
		{
			magnitudes[i] = (float)bins[i].magnitude();
		}
	}

	void accumulate(const Spectrum& other)
	{
		int n = count < other.count ? count : other.count;
		for (int i = 0; i < n; i++)
		{
			magnitudes[i] += other.magnitudes[i];
		}

	}
	void divide(int d)
	{
		if (d <= 0)return;
		float fd = (float)d;
		for (int i = 0; i < count; i++)
		{
			magnitudes[i] /= fd;
		}
	}
	void clear()
	{
		zerofloats(magnitudes, count);
	}
	float norm()const
	{
		float sum = 0;
		for (int i = 0; i < count; i++)
		{
			sum += magnitudes[i] * magnitudes[i];
		}
		return sqrtD(sum);//return float
	}

	void zeroBinsAbove(int indx)
	{
		for (int i = indx; i < count; i++)
		{
			magnitudes[i] = 0;
		}
	}
	float cosineSimilarity(const Spectrum& other)const
	{
		if (count == 0 || other.count == 0)return 0;
		int n = count < other.count ? count : other.count;

		float dot = 0;
		float normA = 0, normB = 0;
		for (int i = 0; i < n; i++)
		{
			dot += magnitudes[i] * other.magnitudes[i];
			normA += magnitudes[i] * magnitudes[i];
			normB += other.magnitudes[i] * other.magnitudes[i];
		}

		float d = sqrtF(normA) * sqrtF(normB);
		if (d < 0.0001f)return  0.f;
		return dot / d;
	}

};



class AudioFile
{
	static unsigned short read16(FILE* f)
	{
		unsigned char b[2];
		fread(b, 1, 2, f);
		return (unsigned short)(b[0] | (b[1] << 8));
	}

	static unsigned int read32(FILE* f)
	{
		unsigned char b[4];
		fread(b, 1, 4, f);
		return (unsigned int)(b[0] | (b[1] << 8) | (b[2] << 16) | (static_cast<unsigned>(b[3]) << 24));
	}

	static bool idMatch(const char* a, const char* b)
	{
		return fourCC(a, b);
	}

	static float shortToFloat(short s)
	{
		return (float)s / 32768.f;
	}

public:

	bool load(const char* path, AudioBuffer& buf)
	{
		FILE* f = fopen(path, "rb");
		if (!f)return false;

		char id[4];
		fread(id, 1, 4, f);
		if (!idMatch(id, "RIFF"))
		{
			fclose(f);
			return false;
		}
		read32(f);
		fread(id, 1, 4, f);
		if (!idMatch(id, "WAVE"))
		{
			fclose(f);
			return false;
		}

		int numC = 1;
		int bitPerSample = 16;
		unsigned int dataSize = 0;
		bool foundData = false;
		bool foundFmt = false;
		while (!foundData)
		{
			if (fread(id, 1, 4, f) != 4)break;

			unsigned int chunkSize = read32(f);
			if (idMatch(id, "fmt "))
			{
				read16(f);
				numC = (int)read16(f);
				read32(f);
				read32(f);
				read16(f);

				bitPerSample = (int)read16(f);
				if (chunkSize > 16)
				{
					fseek(f, (long)(chunkSize - 16), 1);
				}
				foundFmt = true;
			}
			else if (idMatch(id, "data"))
			{
				dataSize = chunkSize;
				foundData = true;
			}
			else
			{
				fseek(f, (long)chunkSize, 1);
			}
		}
		if (!foundData || !foundFmt || dataSize == 0)
		{
			fclose(f);
			return false;
		}

		if (bitPerSample != 16)
		{
			fclose(f);
			return false;
		}

		int bytesPerSample = 2;
		int totalSamples = (int)(dataSize / (unsigned int)(bytesPerSample * numC));
		buf.allocate(totalSamples);

		for (int i = 0; i < totalSamples; i++)
		{
			float mixed = 0.f;
			for (int ch = 0; ch < numC; ch++)
			{
				unsigned char raw[2];
				if (fread(raw, 1, 2, f) != 2)break;
				short int s = (short int)(raw[0] | (raw[1] << 8));
				mixed += shortToFloat(s);
			}
			buf.data[i] = mixed / (float)numC;
		}
		buf.count = totalSamples;
		fclose(f);
		return true;
	}
};

class MicInput
{
	HWAVEIN handle;
	WAVEHDR headers[NUM_BUFS];
	short int* rawBufs[NUM_BUFS];

	float* ring;
	int ringCap;
	int ringWrite;
	int ringRead;

	bool opened;
	bool capturing;

	void  requeue(int i)
	{
		headers[i].dwFlags = 0;
		headers[i].dwBytesRecorded = 0;
		waveInPrepareHeader(handle, &headers[i], sizeof(WAVEHDR));
		waveInAddBuffer(handle, &headers[i], sizeof(WAVEHDR));
	}
};