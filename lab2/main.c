
#include <windows.h>

typedef struct
{
    double* src;
    double* dst;
    int n;
    int start;
    int end;
    int erosion;
} Task;

void print(const char* text)
{
    DWORD written;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),
        text, lstrlenA(text), &written, NULL);
}

void printNumber(double value)
{
    char text[64];
    int whole = (int)value;
    int fraction = (int)((value - whole) * 1000 + 0.5);

    if (fraction == 1000)
    {
        whole++;
        fraction = 0;
    }

    wsprintfA(text, "%d.%03d", whole, fraction);
    print(text);
}

void error(void)
{
    print("System error\n");
    ExitProcess(1);
}

int number(const char* text)
{
    int value = 0;

    while (*text)
    {
        if (*text < '0' || *text > '9' || value > 100000)
            return -1;

        value = value * 10 + *text - '0';
        text++;
    }

    return value;
}

double* createMatrix(int n)
{
    double* matrix = HeapAlloc(GetProcessHeap(),
        0, (SIZE_T)n * n * sizeof(double));

    if (!matrix)
        error();

    return matrix;
}

DWORD WINAPI filter(LPVOID param)
{
    Task* t = (Task*)param;
    int n = t->n;

    for (int i = t->start; i < t->end; i++)
    {
        for (int j = 0; j < n; j++)
        {
            double value = t->src[i * n + j];

            for (int x = i - 1; x <= i + 1; x++)
            {
                for (int y = j - 1; y <= j + 1; y++)
                {
                    if (x < 0 || x >= n || y < 0 || y >= n)
                        continue;

                    double v = t->src[x * n + y];

                    if (t->erosion && v < value)
                        value = v;

                    if (!t->erosion && v > value)
                        value = v;
                }
            }

            t->dst[i * n + j] = value;
        }
    }

    return 0;
}

void calculate(double* input, double* result,
    double* temp, int n, int k, int p,
    int erosion, int demo)
{
    HANDLE threads[1024];
    Task tasks[1024];

    double* src = input;
    double* dst = result;

    for (int step = 0; step < k; step++)
    {
        if (p == 0)
        {
            Task t = { src, dst, n, 0, n, erosion };
            filter(&t);
        }
        else
        {
            for (int i = 0; i < p; i++)
            {
                Task t = { src, dst, n,
                    i * n / p, (i + 1) * n / p, erosion };

                tasks[i] = t;

                threads[i] = CreateThread(NULL, 0,
                    filter, &tasks[i],
                    demo ? CREATE_SUSPENDED : 0, NULL);

                if (!threads[i])
                    error();
            }

            if (demo)
            {
                print("Threads created. Check Task Manager.\n");
                Sleep(15000);

                for (int i = 0; i < p; i++)
                    if (ResumeThread(threads[i]) == (DWORD)-1)
                        error();
            }

            for (int i = 0; i < p; i++)
            {
                if (WaitForSingleObject(threads[i],
                    INFINITE) != WAIT_OBJECT_0)
                    error();

                CloseHandle(threads[i]);
            }
        }

        src = dst;
        dst = (dst == result) ? temp : result;
    }

    if (src != result)
        for (int i = 0; i < n * n; i++)
            result[i] = src[i];
}

void printMatrix(double* matrix, int n)
{
    for (int i = 0; i < n * n; i++)
    {
        printNumber(matrix[i]);
        print((i + 1) % n == 0 ? "\n" : " ");
    }
}

int main(int argc, char* argv[])
{
    if (argc != 4 && argc != 5)
    {
        print("Usage: lab2.exe N K Threads [Demo]\n");
        return 1;
    }

    int n = number(argv[1]);
    int k = number(argv[2]);
    int p = number(argv[3]);
    int demo = argc == 5 ? number(argv[4]) : 0;

    if (n < 1 || n > 5000 || k < 1 || k > 1000 ||
        p < 1 || p > 1024 || demo < 0 || demo > 1)
    {
        print("Invalid arguments\n");
        return 1;
    }

    SYSTEM_INFO info;
    GetSystemInfo(&info);

    print("Logical processors: ");
    printNumber(info.dwNumberOfProcessors);
    print("\n");

    double* input = createMatrix(n);
    double* seq = createMatrix(n);
    double* par = createMatrix(n);
    double* temp = createMatrix(n);

    unsigned int seed = 42;

    for (int i = 0; i < n * n; i++)
    {
        seed = seed * 1664525u + 1013904223u;
        input[i] = (seed % 10000) / 100.0;
    }

    LARGE_INTEGER freq, start, end;

    QueryPerformanceFrequency(&freq);

    double seqTime = 0;
    double parTime = 0;
    int equal = 1;

    if (n <= 10)
    {
        print("Input matrix:\n");
        printMatrix(input, n);
    }

    for (int erosion = 1; erosion >= 0; erosion--)
    {
        QueryPerformanceCounter(&start);
        calculate(input, seq, temp, n, k, 0, erosion, 0);
        QueryPerformanceCounter(&end);

        seqTime += (end.QuadPart - start.QuadPart)
            * 1000.0 / freq.QuadPart;

        QueryPerformanceCounter(&start);
        calculate(input, par, temp, n, k, p, erosion,
            demo && erosion);
        QueryPerformanceCounter(&end);

        parTime += (end.QuadPart - start.QuadPart)
            * 1000.0 / freq.QuadPart;

        for (int i = 0; i < n * n; i++)
            if (seq[i] != par[i])
                equal = 0;

        if (n <= 10)
        {
            print(erosion ? "\nErosion:\n" : "\nDilation:\n");
            printMatrix(par, n);
        }
    }

    print(equal ? "\nResults are equal\n" :
        "\nResults are different\n");

    if (!demo)
    {
        print("Threads: ");
        printNumber(p);

        print("\nSequential time (ms): ");
        printNumber(seqTime);

        print("\nParallel time (ms): ");
        printNumber(parTime);

        if (parTime > 0)
        {
            print("\nSpeedup: ");
            printNumber(seqTime / parTime);

            print("\nEfficiency (%): ");
            printNumber(seqTime / parTime / p * 100);
        }

        print("\n");
    }

    HeapFree(GetProcessHeap(), 0, input);
    HeapFree(GetProcessHeap(), 0, seq);
    HeapFree(GetProcessHeap(), 0, par);
    HeapFree(GetProcessHeap(), 0, temp);

    return equal ? 0 : 1;
}
