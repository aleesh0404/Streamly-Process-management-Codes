/*
 * ============================================================================
 * STREAMLY BACKEND – SYNCHRONIZED SOLUTION (WINDOWS PLATFORM)
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <time.h>
#include <string.h>

#define BUFFER_SIZE 4
#define SIMULATION_TIME 5000

typedef struct {
    int frames[BUFFER_SIZE];
    int write_index;
    int read_index;
    int frame_count;
    int total_written;
    int total_read;
    int corruption;       // 0 = no corruption, 1 = corruption detected
} VideoBuffer;

typedef struct {
    int viewer_count;
    int max_viewers;
    char stream_state[20];
    int stream_id;
} SessionData;

VideoBuffer shared_buffer = {0};
SessionData shared_session = {0};

/* synchronization objects */
HANDLE buffer_mutex;
HANDLE session_mutex;
HANDLE empty_slots;
HANDLE full_slots;

void initialize_shared_resources() {

    shared_buffer.write_index = 0;
    shared_buffer.read_index  = 0;
    shared_buffer.frame_count = 0;
    shared_buffer.total_written = 0;
    shared_buffer.total_read = 0;
    shared_buffer.corruption = 0;

    shared_session.viewer_count = 100;
    shared_session.max_viewers  = 100;
    strcpy(shared_session.stream_state, "LIVE");
    shared_session.stream_id = 12345;
}

/* ---------------------------------------------------------
   P1 – Encoding (producer)
---------------------------------------------------------*/
DWORD WINAPI EncodingThread(LPVOID param) {

    int frame_id = 0;

    while (1) {

        /* wait for empty slot */
        WaitForSingleObject(empty_slots, INFINITE);

        /* lock buffer */
        WaitForSingleObject(buffer_mutex, INFINITE);

        shared_buffer.frames[shared_buffer.write_index] = frame_id++;
        shared_buffer.write_index =
            (shared_buffer.write_index + 1) % BUFFER_SIZE;

        shared_buffer.frame_count++;
        shared_buffer.total_written++;

        // Sanity check for corruption
        if (shared_buffer.frame_count > BUFFER_SIZE)
            shared_buffer.corruption = 1;

        ReleaseMutex(buffer_mutex);

        /* signal filled slot */
        ReleaseSemaphore(full_slots, 1, NULL);

        Sleep(rand() % 6 + 1);
    }
    return 0;
}

/* ---------------------------------------------------------
   P2 – Buffering (consumer)
---------------------------------------------------------*/
DWORD WINAPI BufferingThread(LPVOID param) {

    while (1) {

        /* wait for available frame */
        WaitForSingleObject(full_slots, INFINITE);

        WaitForSingleObject(buffer_mutex, INFINITE);

        int frame = shared_buffer.frames[shared_buffer.read_index];
        shared_buffer.read_index =
            (shared_buffer.read_index + 1) % BUFFER_SIZE;

        shared_buffer.frame_count--;
        shared_buffer.total_read++;

        // Sanity check for corruption
        if (shared_buffer.frame_count < 0)
            shared_buffer.corruption = 1;

        ReleaseMutex(buffer_mutex);

        /* signal empty slot */
        ReleaseSemaphore(empty_slots, 1, NULL);

        (void)frame; /* not used further */

        Sleep(rand() % 6 + 1);
    }
    return 0;
}

/* ---------------------------------------------------------
   P3 – Session management
---------------------------------------------------------*/
DWORD WINAPI SessionThread(LPVOID param) {

    while (1) {

        WaitForSingleObject(session_mutex, INFINITE);

        int current = shared_session.viewer_count;

        current += (rand() % 3) - 1;
        if (current < 0) current = 0;

        shared_session.viewer_count = current;

        if (current > shared_session.max_viewers)
            shared_session.max_viewers = current;

        if (rand() % 20 == 0) {
            if (strcmp(shared_session.stream_state, "LIVE") == 0)
                strcpy(shared_session.stream_state, "BUFFERING");
            else
                strcpy(shared_session.stream_state, "LIVE");
        }

        ReleaseMutex(session_mutex);

        Sleep(rand() % 10 + 5);
    }

    return 0;
}

/* ---------------------------------------------------------
   MAIN
---------------------------------------------------------*/
int main() {

    srand((unsigned int)time(NULL));
    SetConsoleTitle("Streamly Backend – Synchronized Solution");

    printf("\nSTREAMLY BACKEND – SYNCHRONIZED VERSION\n");
    printf("======================================\n");
    printf("Producer–consumer + mutex protection\n\n");
    printf("Press ENTER to start...\n");
    getchar();

    initialize_shared_resources();

    buffer_mutex  = CreateMutex(NULL, FALSE, NULL);
    session_mutex = CreateMutex(NULL, FALSE, NULL);

    empty_slots = CreateSemaphore(NULL, BUFFER_SIZE,
                                  BUFFER_SIZE, NULL);
    full_slots  = CreateSemaphore(NULL, 0,
                                  BUFFER_SIZE, NULL);

    HANDLE threads[5];

    threads[0] = CreateThread(NULL, 0, EncodingThread,  NULL, 0, NULL);
    threads[1] = CreateThread(NULL, 0, EncodingThread,  NULL, 0, NULL);
    threads[2] = CreateThread(NULL, 0, BufferingThread, NULL, 0, NULL);
    threads[3] = CreateThread(NULL, 0, BufferingThread, NULL, 0, NULL);
    threads[4] = CreateThread(NULL, 0, SessionThread,   NULL, 0, NULL);

    Sleep(SIMULATION_TIME);

    for (int i = 0; i < 5; i++)
        TerminateThread(threads[i], 0);

    WaitForMultipleObjects(5, threads, TRUE, INFINITE);

    for (int i = 0; i < 5; i++)
        CloseHandle(threads[i]);

    CloseHandle(buffer_mutex);
    CloseHandle(session_mutex);
    CloseHandle(empty_slots);
    CloseHandle(full_slots);

    printf("\n=====================================\n");
    printf("SAFE EXECUTION SUMMARY\n");
    printf("=====================================\n");

    printf("Frames written    : %d\n", shared_buffer.total_written);
    printf("Frames read       : %d\n", shared_buffer.total_read);
    printf("Buffer corruption : %d\n", shared_buffer.corruption);

    printf("\nViewer count      : %d\n", shared_session.viewer_count);
    printf("Max viewers       : %d\n", shared_session.max_viewers);
    printf("Stream state      : %s\n", shared_session.stream_state);

    printf("\nPress ENTER to exit...\n");
    getchar();

    return 0;
}






