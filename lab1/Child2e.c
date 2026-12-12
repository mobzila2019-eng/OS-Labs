#include <windows.h>

int main(void)
{
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);

    char c, prev = '\0';
    DWORD n;

    while (1)
    {
        if (!ReadFile(in, &c, 1, &n, NULL))
            return GetLastError() == ERROR_BROKEN_PIPE ? 0 : 1;

        if (n == 0)
            break;

        if (c == ' ' && prev == ' ')
            continue;

        prev = c;

        if (!WriteFile(out, &c, 1, &n, NULL) || n != 1)
            return 1;
    }

    return 0;
}