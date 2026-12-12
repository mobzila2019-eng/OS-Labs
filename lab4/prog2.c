#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>

typedef float (*CosFunc)(float, float);
typedef float (*EFunc)(int);

int main(void)
{
    int cmd, x, current = 1;
    float a, dx;

    HMODULE lib = LoadLibraryA("Library1.dll");

    if (!lib)
        return 1;

    CosFunc cos_deriv =
        (CosFunc)GetProcAddress(lib, "cos_derivative");
    EFunc calc_e =
        (EFunc)GetProcAddress(lib, "e");

    while (cos_deriv && calc_e && scanf("%d", &cmd) == 1)
    {
        if (cmd == 0)
        {
            FreeLibrary(lib);
            current = 3 - current;

            lib = LoadLibraryA(current == 1 ?
                "Library1.dll" : "Library2.dll");

            if (!lib)
                return 1;

            cos_deriv =
                (CosFunc)GetProcAddress(lib, "cos_derivative");
            calc_e =
                (EFunc)GetProcAddress(lib, "e");

            printf("Library %d\n", current);
        }
        else if (cmd == 1)
        {
            if (scanf("%f %f", &a, &dx) != 2)
                break;
            if (dx != 0)
                printf("%f\n", cos_deriv(a, dx));
        }
        else if (cmd == 2)
        {
            if (scanf("%d", &x) != 1)
                break;
            if (x > 0)
                printf("%f\n", calc_e(x));
        }
    }

    FreeLibrary(lib);
    return 0;
}