#define BUILD_DLL
#include "contracts.h"
#include <math.h>

__declspec(dllexport) float cos_derivative(float a, float dx)
{
    return (cosf(a + dx) - cosf(a)) / dx;
}

__declspec(dllexport) float e(int x)
{
    return powf(1.0f + 1.0f / x, (float)x);
}