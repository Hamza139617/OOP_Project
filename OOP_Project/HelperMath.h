#pragma once
#include"Constants.h"

inline float absD(float x) { return x < 0 ? -x : x; }

inline float sqrtF(float x)
{
	if (x <= 0)return 0;
	//newton approximation method
	float g = x > 1 ? x * 0.5f : 1.f;
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	g = 0.5f * (g + x / g);
	return g;
}

inline double sqrtD(double x)
{
	if (x <= 0)return 0;
	//newton approximation method
	double g = x > 1 ? x * 0.5 : 1;
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	g = 0.5 * (g + x / g);
	return g;
}

inline float wrapPI(float x)
{
	while (x > PI)x -= TWO_PI;
	while (x < -PI)x += TWO_PI;
	return x;
}

inline float sinF(float x)
{
	x = wrapPI(x);
	//using taylor series
	float x2 = x * x;
	float x3 = x2 * x;
	float x5 = x2 * x3;
	float x7 = x2 * x5;
	float x9 = x2 * x7;
	float x11 = x9 * x2;
	return x - x3 / 6.f + x5 / 120.f - x7 / 5040.f + x9 / 362880.f - x11 / 39916800.f;
}

inline float cosF(float x)
{
	return sinF(x + PI * 0.5f);//cosx=sin(x+pi/2)
}

inline double sinD(double x)
{
	x = wrapPI(x);
	//using taylor series
	double x2 = x * x;
	double x3 = x2 * x;
	double x5 = x2 * x3;
	double x7 = x2 * x5;
	double x9 = x2 * x7;
	double x11 = x9 * x2;
	return x - x3 / 6 + x5 / 120 - x7 / 5040 + x9 / 362880 - x11 / 39916800;

}

inline double cosD(double x)
{
	return sinD(x + PI * 0.5f);//cosx=sin(x+pi/2)
}