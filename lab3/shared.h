
#pragma once
#include <windows.h>

#define SIZE 1024

typedef struct
{
    DWORD length;
    char text[SIZE];
} Buffer;

typedef struct
{
    HANDLE mapping;
    HANDLE semaphore;
    Buffer* data;
} Channel;

void error(void)
{
    DWORD n;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE),
        "System error\n", 13, &n, NULL);
    ExitProcess(1);
}

Channel openChannel(const char* id, int number, int create)
{
    Channel c;
    char name[128];

    wsprintfA(name, "Memory_%s_%d", id, number);

    if (create)
    {
        c.mapping = CreateFileMappingA(
            INVALID_HANDLE_VALUE, NULL,
            PAGE_READWRITE, 0, sizeof(Buffer), name);

        if (!c.mapping || GetLastError() == ERROR_ALREADY_EXISTS)
            error();
    }
    else
        c.mapping = OpenFileMappingA(
            FILE_MAP_ALL_ACCESS, FALSE, name);

    if (!c.mapping)
        error();

    c.data = MapViewOfFile(c.mapping,
        FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Buffer));

    if (!c.data)
        error();

    wsprintfA(name, "Semaphore_%s_%d", id, number);

    if (create)
    {
        c.semaphore = CreateSemaphoreA(NULL, 0, 1, name);

        if (!c.semaphore || GetLastError() == ERROR_ALREADY_EXISTS)
            error();
    }
    else
        c.semaphore = OpenSemaphoreA(
            SYNCHRONIZE | SEMAPHORE_MODIFY_STATE,
            FALSE, name);

    if (!c.semaphore)
        error();

    return c;
}

void waitChannel(Channel c)
{
    if (WaitForSingleObject(c.semaphore, INFINITE)
        != WAIT_OBJECT_0)
        error();
}

void signalChannel(Channel c)
{
    if (!ReleaseSemaphore(c.semaphore, 1, NULL))
        error();
}

void closeChannel(Channel c)
{
    if (!UnmapViewOfFile(c.data))
        error();

    if (!CloseHandle(c.mapping))
        error();

    if (!CloseHandle(c.semaphore))
        error();
}
