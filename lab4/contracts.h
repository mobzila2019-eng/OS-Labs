#pragma once

#ifdef BUILD_DLL
#define API __declspec(dllexport)
#else
#define API __declspec(dllimport)
#endif

API float cos_derivative(float a, float dx);
API float e(int x);