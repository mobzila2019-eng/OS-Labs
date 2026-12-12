
#include "shared.h"

HANDLE startChild(const char* name, const char* id)
{
    STARTUPINFOA si = { 0 };
    PROCESS_INFORMATION pi = { 0 };

    char command[128];
    wsprintfA(command, "%s %s", name, id);

    si.cb = sizeof(si);

    if (!CreateProcessA(name, command,
        NULL, NULL, FALSE, 0,
        NULL, NULL, &si, &pi))
        error();

    CloseHandle(pi.hThread);

    return pi.hProcess;
}

int main(void)
{
    char id[32];
    wsprintfA(id, "%u", GetCurrentProcessId());

    Channel c1 = openChannel(id, 1, 1);
    Channel c2 = openChannel(id, 2, 1);
    Channel c3 = openChannel(id, 3, 1);

    HANDLE child1 = startChild("Child1.exe", id);
    HANDLE child2 = startChild("Child2.exe", id);

    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);

    HANDLE events[3] = { c3.semaphore, child1, child2 };

    char text[SIZE];
    DWORD n, written;

    while (1)
    {
        if (!ReadFile(in, text, SIZE, &n, NULL))
            error();

        if (n == 0 || text[0] == 26)
            break;

        DWORD j = 0;

        for (DWORD i = 0; i < n; i++)
        {
            if (text[i] != '\r')
            {
                c1.data->text[j] = text[i];
                j++;
            }
        }

        if (j == 0)
            continue;

        c1.data->length = j;
        signalChannel(c1);

        if (WaitForMultipleObjects(3, events,
            FALSE, INFINITE) != WAIT_OBJECT_0)
            error();

        n = c3.data->length;

        if (!WriteFile(out, c3.data->text,
            n, &written, NULL) || written != n)
            error();
    }

    c1.data->length = 0;
    signalChannel(c1);

    if (WaitForSingleObject(child1, INFINITE)
        != WAIT_OBJECT_0)
        error();

    if (WaitForSingleObject(child2, INFINITE)
        != WAIT_OBJECT_0)
        error();

    DWORD code1, code2;

    if (!GetExitCodeProcess(child1, &code1) ||
        !GetExitCodeProcess(child2, &code2))
        error();

    CloseHandle(child1);
    CloseHandle(child2);

    closeChannel(c1);
    closeChannel(c2);
    closeChannel(c3);

    return code1 == 0 && code2 == 0 ? 0 : 1;
}
