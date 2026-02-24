/*
 * ============================================================================
 * STREAMLY BACKEND - RACE CONDITION DEMONSTRATION (LINUX PLATFORM)
 * ============================================================================
 * Deliberately UNSAFE implementation to demonstrate race conditions.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <time.h>

#define BUFFER_SIZE 10
#define SIMULATION_TIME 5   // seconds

// ============================================================================
// SHARED DATA (NO SYNCHRONIZATION)
// ============================================================================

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

VideoBuffer shared_buffer;
SessionData shared_session;

// error counters
volatile int buffer_corruptions = 0;
volatile int viewer_count_errors = 0;
volatile int playback_interruptions = 0;
volatile int stream_state_corruptions = 0;

// ============================================================================

void log_error(const char *thread, const char *msg)
{
    printf("[RACE] %s : %s\n", thread, msg);
}

// ============================================================================

void initialize_shared_resources()
{
    memset(&shared_buffer, 0, sizeof(shared_buffer));

    shared_session.viewer_count = 100;
    shared_session.max_viewers  = 100;
    strcpy(shared_session.stream_state, "LIVE");
    shared_session.stream_id = 12345;

    buffer_corruptions = 0;
    viewer_count_errors = 0;
    playback_interruptions = 0;
    stream_state_corruptions = 0;
}

// ============================================================================
// P1 – encoder (producer)
// ============================================================================

void* EncodingThread(void *arg)
{
    int frame_id = 0;

    while (1) {

        int current_write = shared_buffer.write_index;

        usleep((rand() % 5 + 1) * 1000);

        shared_buffer.frames[current_write] = frame_id++;
        shared_buffer.write_index = (current_write + 1) % BUFFER_SIZE;

        // non-atomic update
        shared_buffer.frame_count++;

        if (shared_buffer.frame_count > BUFFER_SIZE) {
            buffer_corruptions++;
            log_error("P1 Encoding", "BUFFER OVERFLOW");
            shared_buffer.frame_count = BUFFER_SIZE;
        }

        shared_buffer.total_written++;

        usleep((rand() % 8 + 2) * 1000);
    }

    return NULL;
}

// ============================================================================
// P2 – buffering / delivery (consumer)
// ============================================================================

void* BufferingThread(void *arg)
{
    while (1) {

        int current_read = shared_buffer.read_index;

        usleep((rand() % 6 + 1) * 1000);

        if (shared_buffer.frame_count <= 0) {
            playback_interruptions++;
            log_error("P2 Buffering", "BUFFER UNDERFLOW");
            usleep(50 * 1000);
            continue;
        }

        int frame = shared_buffer.frames[current_read];

        shared_buffer.read_index =
            (current_read + 1) % BUFFER_SIZE;

        // non-atomic update
        shared_buffer.frame_count--;

        if (frame < 0 || frame > 1000000) {
            buffer_corruptions++;
            log_error("P2 Buffering", "CORRUPTED FRAME");
        }

        shared_buffer.total_read++;

        usleep((rand() % 10 + 3) * 1000);
    }

    return NULL;
}

// ============================================================================
// P3 – session management
// ============================================================================

void* SessionThread(void *arg)
{
    while (1) {

        int current_viewers = shared_session.viewer_count;

        usleep((rand() % 4 + 1) * 1000);

        current_viewers += (rand() % 3) - 1;

        if (current_viewers < 0)
            current_viewers = 0;

        if (current_viewers > shared_session.max_viewers)
            shared_session.max_viewers = current_viewers;

        shared_session.viewer_count = current_viewers;

        if (shared_session.viewer_count < 0) {
            viewer_count_errors++;
            log_error("P3 Session", "NEGATIVE VIEWER COUNT");
            shared_session.viewer_count = 0;
        }

        // state update (string race)
        if (rand() % 100 < 2) {

            char new_state[20];

            if (strcmp(shared_session.stream_state, "LIVE") == 0 &&
                rand() % 10 == 0) {

                strcpy(new_state, "BUFFERING");

            } else if (strcmp(shared_session.stream_state, "BUFFERING") == 0 &&
                       rand() % 5 == 0) {

                strcpy(new_state, "LIVE");

            } else {
                strcpy(new_state, shared_session.stream_state);
            }

            usleep((rand() % 3 + 1) * 1000);

            strcpy(shared_session.stream_state, new_state);

            if (strcmp(shared_session.stream_state, "LIVE") != 0 &&
                strcmp(shared_session.stream_state, "BUFFERING") != 0 &&
                strcmp(shared_session.stream_state, "ENDED") != 0) {

                stream_state_corruptions++;
                log_error("P3 Session", "INVALID STREAM STATE");
                strcpy(shared_session.stream_state, "LIVE");
            }
        }

        usleep((rand() % 15 + 5) * 1000);
    }

    return NULL;
}

// ============================================================================

int main()
{
    srand(time(NULL));

    printf("\nSTREAMLY – Linux race condition demo\n");
    printf("-----------------------------------\n");
    printf("Running unsynchronized threads...\n\n");

    initialize_shared_resources();

    pthread_t t1, t2, t3;

    pthread_create(&t1, NULL, EncodingThread, NULL);
    pthread_create(&t2, NULL, BufferingThread, NULL);
    pthread_create(&t3, NULL, SessionThread, NULL);

    sleep(SIMULATION_TIME);

    // Brutal termination (intentional – demo only)
    pthread_cancel(t1);
    pthread_cancel(t2);
    pthread_cancel(t3);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);

    printf("\n=====================================\n");
    printf("SIMULATION RESULT\n");
    printf("=====================================\n");

    printf("Frames written : %d\n", shared_buffer.total_written);
    printf("Frames read    : %d\n", shared_buffer.total_read);
    printf("Buffer corrupt : %d\n", buffer_corruptions);
    printf("Playback stalls: %d\n", playback_interruptions);

    printf("\nViewer count   : %d\n", shared_session.viewer_count);
    printf("Max viewers    : %d\n", shared_session.max_viewers);
    printf("Stream state   : %s\n", shared_session.stream_state);
    printf("Viewer errors  : %d\n", viewer_count_errors);
    printf("State corrupt  : %d\n", stream_state_corruptions);

    printf("\nThis Linux version is intentionally UNSAFE.\n");
    printf("It demonstrates the same Streamly race conditions\n");
    printf("as your Windows implementation.\n");

    return 0;
}





