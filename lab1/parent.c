#include <windows.h>

void error(void)
{
    DWORD n;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE),
        "System error\n", 13, &n, NULL);
    ExitProcess(1);
}

HANDLE startChild(LPCSTR name, HANDLE in, HANDLE out)
{
    STARTUPINFOA si = { 0 };
    PROCESS_INFORMATION pi = { 0 };

    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = in;
    si.hStdOutput = out;
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    if (!CreateProcessA(name, NULL, NULL, NULL,
        TRUE, 0, NULL, NULL, &si, &pi))
        error();

    CloseHandle(pi.hThread);
    return pi.hProcess;
}

DWORD WINAPI readResult(LPVOID param)
{
    HANDLE pipe = (HANDLE)param;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);

    char c;
    DWORD n;

    while (1)
    {
        if (!ReadFile(pipe, &c, 1, &n, NULL))
        {
            if (GetLastError() == ERROR_BROKEN_PIPE)
                break;

            error();
        }

        if (n == 0)
            break;

        if (!WriteFile(out, &c, 1, &n, NULL) || n != 1)
            error();
    }

    return 0;
}

int main(void)
{
    HANDLE r1 = NULL, w1 = NULL;
    HANDLE r2 = NULL, w2 = NULL;
    HANDLE r3 = NULL, w3 = NULL;

    SECURITY_ATTRIBUTES sa = { 0 };
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    if (!CreatePipe(&r1, &w1, &sa, 0) ||
        !CreatePipe(&r2, &w2, &sa, 0) ||
        !CreatePipe(&r3, &w3, &sa, 0))
        error();

    if (!SetHandleInformation(w1, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(r2, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(r3, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(w3, HANDLE_FLAG_INHERIT, 0))
        error();

    HANDLE child1 = startChild("Child1.exe", r1, w2);

    CloseHandle(r1);
    CloseHandle(w2);

    if (!SetHandleInformation(r2, HANDLE_FLAG_INHERIT,
        HANDLE_FLAG_INHERIT) ||
        !SetHandleInformation(w3, HANDLE_FLAG_INHERIT,
            HANDLE_FLAG_INHERIT))
        error();

    HANDLE child2 = startChild("Child2.exe", r2, w3);

    CloseHandle(r2);
    CloseHandle(w3);

    HANDLE thread = CreateThread(NULL, 0, readResult,
        r3, 0, NULL);

    if (thread == NULL)
        error();

    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    char c;
    DWORD n;

    while (1)
    {
        if (!ReadFile(in, &c, 1, &n, NULL))
            error();

        if (n == 0 || c == 26)
            break;

        if (c == '\r')
            continue;

        if (!WriteFile(w1, &c, 1, &n, NULL) || n != 1)
            error();
    }

    CloseHandle(w1);

    if (WaitForSingleObject(thread, INFINITE) != WAIT_OBJECT_0 ||
        WaitForSingleObject(child1, INFINITE) != WAIT_OBJECT_0 ||
        WaitForSingleObject(child2, INFINITE) != WAIT_OBJECT_0)
        error();

    CloseHandle(r3);
    CloseHandle(thread);
    CloseHandle(child1);
    CloseHandle(child2);

    return 0;
}