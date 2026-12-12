#include <windows.h>

int main(void)
{
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);

    char c;
    DWORD n;

    while (1)
    {
        if (!ReadFile(in, &c, 1, &n, NULL))
            return GetLastError() == ERROR_BROKEN_PIPE ? 0 : 1;

        if (n == 0)
            break;

        if (c >= 'a' && c <= 'z')
            c = c - 'a' + 'A';

        if (!WriteFile(out, &c, 1, &n, NULL) || n != 1)
            return 1;
    }

    return 0;
}