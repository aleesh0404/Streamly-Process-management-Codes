/*
 * ============================================================================
 * STREAMLY BACKEND – RACE CONDITION DEMONSTRATION (WINDOWS PLATFORM)
 * (INTENTIONALLY MADE HIGHLY RACE-PRONE FOR COURSEWORK DEMO)
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <time.h>
#include <string.h>

// ---------------------------------------------------------------------------
// VERY SMALL BUFFER TO INCREASE CONTENTION
// ---------------------------------------------------------------------------
#define BUFFER_SIZE 4
#define SIMULATION_TIME 5000

// ---------------------------------------------------------------------------
// SHARED DATA
// ---------------------------------------------------------------------------
typedef struct {
    int frames[BUFFER_SIZE];
    int write_index;
    int read_index;
    int frame_count;
    int total_written;
    int total_read;
} VideoBuffer;

typedef struct {
    int viewer_count;
    int max_viewers;
    char stream_state[20];
    int stream_id;
} SessionData;

VideoBuffer shared_buffer = {0};
SessionData shared_session = {0};

volatile int buffer_corruptions = 0;
volatile int viewer_count_errors = 0;
volatile int playback_interruptions = 0;
volatile int stream_state_corruptions = 0;

// ---------------------------------------------------------------------------

void log_error(const char *thread_name, const char *error_msg) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, 12);
    printf("[RACE] %s : %s\n", thread_name, error_msg);
    SetConsoleTextAttribute(hConsole, 7);
}

void initialize_shared_resources() {

    shared_buffer.write_index = 0;
    shared_buffer.read_index = 0;
    shared_buffer.frame_count = 0;
    shared_buffer.total_written = 0;
    shared_buffer.total_read = 0;

    shared_session.viewer_count = 100;
    shared_session.max_viewers  = 100;
    strcpy(shared_session.stream_state, "LIVE");
    shared_session.stream_id = 12345;

    buffer_corruptions = 0;
    viewer_count_errors = 0;
    playback_interruptions = 0;
    stream_state_corruptions = 0;
}

// ---------------------------------------------------------------------------
// P1 – Live video encoding (PRODUCER)
// ---------------------------------------------------------------------------
DWORD WINAPI EncodingThread(LPVOID param) {

    int frame_id = 0;

    while (1) {

        int current_write = shared_buffer.write_index;

        Sleep(0); // force context switch

        shared_buffer.frames[current_write] = frame_id++;

        int next = (current_write + 1) % BUFFER_SIZE;
        Sleep(0);
        shared_buffer.write_index = next;

        // split update (lost update race)
        int tmp = shared_buffer.frame_count;
        Sleep(0);
        shared_buffer.frame_count = tmp + 1;

        if (shared_buffer.frame_count > BUFFER_SIZE) {
            buffer_corruptions++;
            log_error("P1 Encoding", "BUFFER OVERFLOW");
            shared_buffer.frame_count = BUFFER_SIZE;
        }

        shared_buffer.total_written++;

        Sleep(rand() % 6 + 1);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// P2 – Buffering & delivery (CONSUMER)
// ---------------------------------------------------------------------------
DWORD WINAPI BufferingThread(LPVOID param) {

    while (1) {

        int current_read = shared_buffer.read_index;

        Sleep(0);

        if (shared_buffer.frame_count <= 0) {
            playback_interruptions++;
            log_error("P2 Buffering", "BUFFER UNDERFLOW");
            Sleep(30);
            continue;
        }

        int frame = shared_buffer.frames[current_read];

        int next = (current_read + 1) % BUFFER_SIZE;
        Sleep(0);
        shared_buffer.read_index = next;

        int tmp = shared_buffer.frame_count;
        Sleep(0);
        shared_buffer.frame_count = tmp - 1;

        if (frame < 0 || frame > 1000000) {
            buffer_corruptions++;
            log_error("P2 Buffering", "CORRUPTED FRAME");
        }

        shared_buffer.total_read++;

        Sleep(rand() % 6 + 1);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// P3 – Session management
// ---------------------------------------------------------------------------
DWORD WINAPI SessionThread(LPVOID param) {

    while (1) {

        int current = shared_session.viewer_count;

        Sleep(0);

        current += (rand() % 3) - 1;
        if (current < 0) current = 0;

        if (current > shared_session.max_viewers) {
            shared_session.max_viewers = current;
        }

        Sleep(0);
        shared_session.viewer_count = current;

        if (shared_session.viewer_count < 0) {
            viewer_count_errors++;
            log_error("P3 Session", "NEGATIVE VIEWER COUNT");
            shared_session.viewer_count = 0;
        }

        // --- deliberately unsafe partial state write ---
        if (rand() % 50 == 0) {

            char new_state[20];

            if (strcmp(shared_session.stream_state, "LIVE") == 0)
                strcpy(new_state, "BUFFERING");
            else
                strcpy(new_state, "LIVE");

            memcpy(shared_session.stream_state, new_state, 2);
            Sleep(0);
            memcpy(shared_session.stream_state + 2,
                   new_state + 2,
                   strlen(new_state) - 1);

            if (strcmp(shared_session.stream_state, "LIVE") != 0 &&
                strcmp(shared_session.stream_state, "BUFFERING") != 0 &&
                strcmp(shared_session.stream_state, "ENDED") != 0) {

                stream_state_corruptions++;
                log_error("P3 Session", "INVALID STREAM STATE");
                strcpy(shared_session.stream_state, "LIVE");
            }
        }

        Sleep(rand() % 10 + 5);
    }

    return 0;
}

// ---------------------------------------------------------------------------
// MAIN
// ---------------------------------------------------------------------------
int main() {

    srand((unsigned int)time(NULL));
    SetConsoleOutputCP(65001);
    SetConsoleTitle("Streamly Backend – Race Condition Demo (Highly Unsafe)");

    printf("\nSTREAMLY BACKEND – RACE CONDITION DEMO\n");
    printf("=====================================\n");
    printf("Multiple producers & consumers.\n");
    printf("No synchronization. Forced rescheduling.\n\n");
    printf("Press ENTER to start...\n");
    getchar();

    initialize_shared_resources();

    // 2 encoders + 2 buffering + 1 session thread
    HANDLE threads[5];

    threads[0] = CreateThread(NULL, 0, EncodingThread, NULL, 0, NULL);
    threads[1] = CreateThread(NULL, 0, EncodingThread, NULL, 0, NULL);
    threads[2] = CreateThread(NULL, 0, BufferingThread, NULL, 0, NULL);
    threads[3] = CreateThread(NULL, 0, BufferingThread, NULL, 0, NULL);
    threads[4] = CreateThread(NULL, 0, SessionThread,   NULL, 0, NULL);

    Sleep(SIMULATION_TIME);

    for (int i = 0; i < 5; i++)
        TerminateThread(threads[i], 0);

    WaitForMultipleObjects(5, threads, TRUE, INFINITE);

    for (int i = 0; i < 5; i++)
        CloseHandle(threads[i]);

    printf("\n=====================================\n");
    printf("SIMULATION RESULTS\n");
    printf("=====================================\n");

    printf("Frames written : %d\n", shared_buffer.total_written);
    printf("Frames read    : %d\n", shared_buffer.total_read);
    printf("Buffer corruptions     : %d\n", buffer_corruptions);
    printf("Playback interruptions : %d\n", playback_interruptions);

    printf("\nViewer count   : %d\n", shared_session.viewer_count);
    printf("Peak viewers   : %d\n", shared_session.max_viewers);
    printf("Stream state   : %s\n", shared_session.stream_state);
    printf("Viewer errors  : %d\n", viewer_count_errors);
    printf("State corruptions : %d\n", stream_state_corruptions);

    printf("\nPress ENTER to exit...\n");
    getchar();

    return 0;
}






