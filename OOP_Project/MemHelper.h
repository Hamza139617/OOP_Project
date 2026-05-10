#pragma once

inline void memset(void* dest, int val, int bytes)
{
	unsigned char* p = (unsigned char*)dest;
	unsigned char v = (unsigned char)val;
	for (int i = 0; i < bytes; i++)
	{
		p[i] = v;
	}
}

inline void zerofloats(float* dest, int count)
{
	for (int i = 0; i < count; i++)
	{
		dest[i] = 0;
	}
}

inline void memcpy(void* dest, const void* src, int bytes)
{
	unsigned char* d = (unsigned char*)dest;
	const unsigned char* s = (const unsigned char*)src;
	for (int i = 0; i < bytes; i++)
	{
		d[i] = s[i];
	}
}

inline void floatcpy(float* dest, const float* src, int count)
{
	for (int i = 0; i < count; i++)
	{
		dest[i] = src[i];
	}
}

inline void memmove(void* dest, const void* src, int bytes)
{
	unsigned char* d = (unsigned char*)dest;
	const unsigned char* s = (const unsigned char*)src;

	if (s == d || bytes <= 0)return;
	if (d < s)
	{	
		for (int i = 0; i < bytes; i++)
		{
			d[i] = s[i];
		}
	}
	else
	{
		for (int i = bytes - 1; i>=0; i--)
		{
			d[i] = s[i];
		}
	}
}

inline void floatmove(float* dest, const float* src, int count)
{
	if (dest == src || count <= 0)return;
	if (dest < src)
	{
		for (int i = 0; i < count; i++)
		{
			dest[i] = src[i];
		}
	}
	else
	{
		for (int i = count - 1; i >= 0; i--)
		{
			dest[i] = src[i];
		}
	}
}

inline int memcmp(const void* a, const void* b, int bytes)
{
	const unsigned char* pa = (const unsigned char*)a;
	const unsigned char* pb = (const unsigned char*)b;
	for (int i = 0; i < bytes; i++)
	{
		if (pa[i] != pb[i])
			return (int)pa[i] - (int)pb[i];
	}
}

inline bool fourCC(const char* a, const char* b)
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

inline int strLen(const char* s)
{
	int n = 0;
	while (s && s[n])n++;
	return n;
}

inline void strcpy(char* dest, const char* src, int maxLen)
{
	int i = 0;
	while (src && src[i] && i < maxLen - 1)
	{
		dest[i] = src[i];
		i++;
	}
	dest[i] = '\0';
}