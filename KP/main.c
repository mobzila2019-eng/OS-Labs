#include <windows.h>
#pragma comment(lib, "User32.lib")

#define MAX_JOBS 100

int n;
int graph[MAX_JOBS][MAX_JOBS];
int indegree[MAX_JOBS];
int order[MAX_JOBS];
char commands[MAX_JOBS][256];

void print(const char* text)
{
    DWORD written;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),
        text, lstrlenA(text), &written, NULL);
}

int readConfig(const char* path)
{
    n = GetPrivateProfileIntA("DAG", "count", 0, path);
    if (n < 1 || n > MAX_JOBS) return 0;

    for (int i = 0; i < n; i++)
    {
        char section[32];
        wsprintfA(section, "Job%d", i + 1);

        if (!GetPrivateProfileStringA(section, "command",
            "", commands[i], 256, path)) return 0;

        char deps[512];
        GetPrivateProfileStringA(section, "deps", "-", deps, 512, path);
        if (lstrcmpA(deps, "-") == 0) continue;

        int j = 0;
        while (deps[j])
        {
            int d = 0;
            if (deps[j] < '0' || deps[j] > '9') return 0;

            while (deps[j] >= '0' && deps[j] <= '9')
            {
                d = d * 10 + deps[j] - '0';
                if (d > n) return 0;
                j++;
            }

            if (d < 1 || graph[d - 1][i]) return 0;
            graph[d - 1][i] = 1;
            indegree[i]++;

            if (deps[j] == '\0') break;
            if (deps[j] != ',') return 0;
            j++;
            if (!deps[j]) return 0;
        }
    }
    return 1;
}

int checkConnected(void)
{
    int visited[MAX_JOBS] = { 0 };
    int queue[MAX_JOBS];
    int head = 0, tail = 0;

    queue[tail++] = 0;
    visited[0] = 1;

    while (head < tail)
    {
        int u = queue[head++];
        for (int v = 0; v < n; v++)
        {
            if (!visited[v] && (graph[u][v] || graph[v][u]))
            {
                visited[v] = 1;
                queue[tail++] = v;
            }
        }
    }
    return tail == n;
}

int checkStartEnd(void)
{
    int start = 0, end = 0;

    for (int i = 0; i < n; i++)
    {
        if (indegree[i] == 0) start = 1;

        int outgoing = 0;
        for (int j = 0; j < n; j++)
            outgoing += graph[i][j];

        if (outgoing == 0) end = 1;
    }
    return start && end;
}

int topologicalSort(void)
{
    int deg[MAX_JOBS];
    int queue[MAX_JOBS];
    int head = 0, tail = 0;

    for (int i = 0; i < n; i++)
    {
        deg[i] = indegree[i];
        if (deg[i] == 0) queue[tail++] = i;
    }

    while (head < tail)
    {
        int u = queue[head];
        order[head++] = u;

        for (int v = 0; v < n; v++)
        {
            if (graph[u][v])
            {
                deg[v]--;
                if (deg[v] == 0) queue[tail++] = v;
            }
        }
    }
    return tail == n;
}

int runJob(int id)
{
    STARTUPINFOA si = { 0 };
    PROCESS_INFORMATION pi = { 0 };
    si.cb = sizeof(si);

    char cmd[512];
    wsprintfA(cmd, "cmd.exe /C %s", commands[id]);

    if (!CreateProcessA(NULL, cmd, NULL, NULL,
        FALSE, 0, NULL, NULL, &si, &pi)) return 0;

    DWORD code = 1;
    BOOL ok = WaitForSingleObject(pi.hProcess, INFINITE) == WAIT_OBJECT_0;
    if (ok) ok = GetExitCodeProcess(pi.hProcess, &code);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return ok && code == 0;
}

int main(int argc, char* argv[])
{
    char path[MAX_PATH];
    DWORD len = GetFullPathNameA(
        argc > 1 ? argv[1] : "config.ini",
        MAX_PATH, path, NULL);

    if (!len || len >= MAX_PATH || !readConfig(path))
    {
        print("Error: invalid config\n");
        return 1;
    }

    if (!topologicalSort())
    {
        print("Error: graph contains a cycle\n");
        return 1;
    }

    if (!checkConnected())
    {
        print("Error: graph is not connected\n");
        return 1;
    }

    if (!checkStartEnd())
    {
        print("Error: no start or end jobs\n");
        return 1;
    }

    print("DAG is valid\n");

    for (int i = 0; i < n; i++)
    {
        char text[64];
        int id = order[i];
        wsprintfA(text, "Starting Job%d\n", id + 1);
        print(text);

        if (!runJob(id))
        {
            print("Job failed. DAG stopped.\n");
            return 1;
        }
        print("Job completed\n");
    }

    print("All jobs completed successfully\n");
    return 0;
}
