#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include "../Library1/contracts.h"

int main(void)
{
    int cmd, x;
    float a, dx;

    while (scanf("%d", &cmd) == 1)
    {
        if (cmd == 1)
        {
            if (scanf("%f %f", &a, &dx) != 2)
                return 1;
            if (dx != 0)
                printf("%f\n", cos_derivative(a, dx));
        }
        else if (cmd == 2)
        {
            if (scanf("%d", &x) != 1)
                return 1;
            if (x > 0)
                printf("%f\n", e(x));
        }
    }

    return 0;
}