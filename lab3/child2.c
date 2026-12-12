
#include "shared.h"
int main(int argc, char* argv[])
{
    if (argc != 2)
        return 1;

    Channel in = openChannel(argv[1], 2, 0);
    Channel out = openChannel(argv[1], 3, 0);

    char prev = '\0';

    while (1)
    {
        waitChannel(in);

        DWORD n = in.data->length;

        if (n == 0)
        {
            out.data->length = 0;
            signalChannel(out);
            break;
        }

        DWORD j = 0;

        for (DWORD i = 0; i < n; i++)
        {
            char c = in.data->text[i];

            if (c == ' ' && prev == ' ')
                continue;

            out.data->text[j] = c;
            j++;
            prev = c;
        }

        out.data->length = j;
        signalChannel(out);
    }

    closeChannel(in);
    closeChannel(out);

    return 0;
}
