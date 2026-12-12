
#include "shared.h"
int main(int argc, char* argv[])
{
    if (argc != 2)
        return 1;

    Channel in = openChannel(argv[1], 1, 0);
    Channel out = openChannel(argv[1], 2, 0);

    while (1)
    {
        waitChannel(in);

        DWORD n = in.data->length;
        out.data->length = n;

        if (n == 0)
        {
            signalChannel(out);
            break;
        }

        for (DWORD i = 0; i < n; i++)
        {
            char c = in.data->text[i];

            if (c >= 'a' && c <= 'z')
                c = c - 'a' + 'A';

            out.data->text[i] = c;
        }

        signalChannel(out);
    }

    closeChannel(in);
    closeChannel(out);

    return 0;
}
