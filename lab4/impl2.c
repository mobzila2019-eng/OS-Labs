#define BUILD_DLL
#include "../Library1/contracts.h"
#include <math.h>

__declspec(dllexport) float cos_derivative(float a, float dx)
{
    return (cosf(a + dx) - cosf(a - dx)) / (2 * dx);
}

__declspec(dllexport) float e(int x)
{
    float sum = 1.0f;
    float term = 1.0f;

    for (int i = 1; i <= x; i++)
    {
        term /= i;
        sum += term;
    }

    return sum;
}