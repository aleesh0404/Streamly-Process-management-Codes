#include <windows.h>
#include <stdio.h>
#include <psapi.h>

#define PIPE_NAME "\\\\.\\pipe\\VideoPipe"
#define FRAME_SIZE 1024
#define NUM_FRAMES 200
#define STREAM_DELAY_MS 0  // no delay to maximize FPS

typedef struct {
    double blockingTime[NUM_FRAMES];
    double latency[NUM_FRAMES];
    int framesDelivered;
} Stats;

Stats stats;

// Encoder thread
DWORD WINAPI EncodingThread(LPVOID lpParam) {
    HANDLE hPipe = CreateNamedPipeA(
        PIPE_NAME,
        PIPE_ACCESS_OUTBOUND | FILE_FLAG_OVERLAPPED,
        PIPE_TYPE_BYTE | PIPE_WAIT,
        1,
        FRAME_SIZE * NUM_FRAMES, // big enough buffer for all frames
        FRAME_SIZE * NUM_FRAMES,
        0,
        NULL
    );

    if (hPipe == INVALID_HANDLE_VALUE) return 1;

    ConnectNamedPipe(hPipe, NULL);

    char buffer[FRAME_SIZE];
    DWORD bytesWritten;
    OVERLAPPED ol = {0};
    ol.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    for (int i = 0; i < NUM_FRAMES; i++) {
        memset(buffer, i % 256, FRAME_SIZE);

        LARGE_INTEGER startFrame, endFrame, freq;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&startFrame);

        // Always write, no frame drops
        WriteFile(hPipe, buffer, FRAME_SIZE, &bytesWritten, &ol);
        WaitForSingleObject(ol.hEvent, INFINITE);

        QueryPerformanceCounter(&endFrame);
        double duration = (double)(endFrame.QuadPart - startFrame.QuadPart) / freq.QuadPart;
        stats.blockingTime[i] = duration;
        stats.latency[i] = duration;
    }

    CloseHandle(ol.hEvent);
    CloseHandle(hPipe);
    return 0;
}

// Streaming thread
DWORD WINAPI StreamingThread(LPVOID lpParam) {
    Sleep(100); // short wait for pipe server

    HANDLE hPipe = CreateFileA(
        PIPE_NAME,
        GENERIC_READ,
        0, NULL, OPEN_EXISTING, 0, NULL
    );

    if (hPipe == INVALID_HANDLE_VALUE) return 1;

    char buffer[FRAME_SIZE];
    DWORD bytesRead;
    stats.framesDelivered = 0;

    for (int i = 0; i < NUM_FRAMES; i++) {
        if (ReadFile(hPipe, buffer, FRAME_SIZE, &bytesRead, NULL)) {
            stats.framesDelivered++;
        }
        // no delay
    }

    CloseHandle(hPipe);
    return 0;
}

// Resource usage
void printResourceUsage() {
    FILETIME ftCreation, ftExit, ftKernel, ftUser;
    GetProcessTimes(GetCurrentProcess(), &ftCreation, &ftExit, &ftKernel, &ftUser);

    ULONGLONG kernel = (((ULONGLONG)ftKernel.dwHighDateTime) << 32) | ftKernel.dwLowDateTime;
    ULONGLONG user = (((ULONGLONG)ftUser.dwHighDateTime) << 32) | ftUser.dwLowDateTime;

    PROCESS_MEMORY_COUNTERS pmc;
    GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));

    printf("\n--- Resource Usage ---\n");
    printf("Kernel CPU time: %.2f sec\n", kernel / 10000000.0);
    printf("User CPU time: %.2f sec\n", user / 10000000.0);
    printf("Memory usage: %.2f MB\n", pmc.WorkingSetSize / 1024.0 / 1024.0);
}

int main() {
    stats.framesDelivered = 0;

    LARGE_INTEGER freq, startAll, endAll;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&startAll);

    HANDLE threads[2];
    threads[0] = CreateThread(NULL, 0, EncodingThread, NULL, 0, NULL);
    threads[1] = CreateThread(NULL, 0, StreamingThread, NULL, 0, NULL);

    WaitForMultipleObjects(2, threads, TRUE, INFINITE);

    QueryPerformanceCounter(&endAll);
    double totalTime = (double)(endAll.QuadPart - startAll.QuadPart) / freq.QuadPart;

    CloseHandle(threads[0]);
    CloseHandle(threads[1]);

    double avgBlocking = 0.0, avgLatency = 0.0;
    for (int i = 0; i < NUM_FRAMES; i++) {
        avgBlocking += stats.blockingTime[i];
        avgLatency += stats.latency[i];
    }
    avgBlocking /= NUM_FRAMES;
    avgLatency /= NUM_FRAMES;

    int framesDropped = NUM_FRAMES - stats.framesDelivered;
    if (framesDropped < 0) framesDropped = 0;

    printf("\n--- IPC Statistics ---\n");
    printf("Total frames attempted: %d\n", NUM_FRAMES);
    printf("Frames dropped : %d\n", framesDropped);
    printf("Frames delivered: %d\n", stats.framesDelivered);
    printf("Total time: %.4f sec\n", totalTime);
    printf("Average blocking per frame: %.4f sec\n", avgBlocking);
    printf("Average latency per frame: %.4f sec\n", avgLatency);
    printf("Effective FPS: %.2f\n", stats.framesDelivered / totalTime);

    printResourceUsage();
    printf("\nDemo finished.\n");
    return 0;
}








