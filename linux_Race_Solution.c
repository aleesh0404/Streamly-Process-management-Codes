/*
 * ============================================================================
 * STREAMLY BACKEND – SYNCHRONIZED SOLUTION (LINUX PLATFORM)
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <time.h>

#define BUFFER_SIZE 10
#define SIMULATION_TIME 5   // seconds

typedef struct {
    int frames[BUFFER_SIZE];
    int write_index;
    int read_index;
    int frame_count;
    int total_written;
    int total_read;
    int corruption;   // 0 = no corruption, 1 = detected
} VideoBuffer;

typedef struct {
    int viewer_count;
    int max_viewers;
    char stream_state[20];
    int stream_id;
} SessionData;

/* Shared resources */
VideoBuffer shared_buffer;
SessionData shared_session;

/* Synchronization primitives */
pthread_mutex_t buffer_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t buffer_not_full  = PTHREAD_COND_INITIALIZER;
pthread_cond_t buffer_not_empty = PTHREAD_COND_INITIALIZER;

pthread_mutex_t session_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Initialize shared resources */
void initialize_shared_resources() {
    memset(&shared_buffer, 0, sizeof(shared_buffer));

    shared_session.viewer_count = 100;
    shared_session.max_viewers  = 100;
    strcpy(shared_session.stream_state, "LIVE");
    shared_session.stream_id = 12345;
}

/* Producer: Encoding thread */
void* EncodingThread(void *arg) {
    int frame_id = 0;

    while (1) {
        pthread_mutex_lock(&buffer_mutex);

        /* Wait until buffer has empty slot */
        while (shared_buffer.frame_count == BUFFER_SIZE)
            pthread_cond_wait(&buffer_not_full, &buffer_mutex);

        shared_buffer.frames[shared_buffer.write_index] = frame_id++;
        shared_buffer.write_index = (shared_buffer.write_index + 1) % BUFFER_SIZE;
        shared_buffer.frame_count++;
        shared_buffer.total_written++;

        /* Sanity check */
        if (shared_buffer.frame_count > BUFFER_SIZE)
            shared_buffer.corruption = 1;

        pthread_cond_signal(&buffer_not_empty);
        pthread_mutex_unlock(&buffer_mutex);

        usleep((rand() % 5 + 1) * 1000);
    }
    return NULL;
}

/* Consumer: Buffering thread */
void* BufferingThread(void *arg) {
    while (1) {
        pthread_mutex_lock(&buffer_mutex);

        /* Wait until buffer has at least one frame */
        while (shared_buffer.frame_count == 0)
            pthread_cond_wait(&buffer_not_empty, &buffer_mutex);

        int frame = shared_buffer.frames[shared_buffer.read_index];
        shared_buffer.read_index = (shared_buffer.read_index + 1) % BUFFER_SIZE;
        shared_buffer.frame_count--;
        shared_buffer.total_read++;

        /* Sanity check */
        if (shared_buffer.frame_count < 0)
            shared_buffer.corruption = 1;

        pthread_cond_signal(&buffer_not_full);
        pthread_mutex_unlock(&buffer_mutex);

        (void)frame;
        usleep((rand() % 8 + 2) * 1000);
    }
    return NULL;
}

/* Session management thread */
void* SessionThread(void *arg) {
    while (1) {
        pthread_mutex_lock(&session_mutex);

        int current_viewers = shared_session.viewer_count;
        current_viewers += (rand() % 3) - 1;
        if (current_viewers < 0) current_viewers = 0;
        shared_session.viewer_count = current_viewers;

        if (current_viewers > shared_session.max_viewers)
            shared_session.max_viewers = current_viewers;

        /* Random state change */
        if (rand() % 20 == 0) {
            if (strcmp(shared_session.stream_state, "LIVE") == 0)
                strcpy(shared_session.stream_state, "BUFFERING");
            else
                strcpy(shared_session.stream_state, "LIVE");
        }

        pthread_mutex_unlock(&session_mutex);
        usleep((rand() % 15 + 5) * 1000);
    }
    return NULL;
}

/* Main */
int main() {
    srand(time(NULL));
    printf("\nSTREAMLY BACKEND – SYNCHRONIZED LINUX VERSION\n");
    printf("=============================================\n");
    printf("Producer–consumer + mutex + condition variables\n\n");

    initialize_shared_resources();

    pthread_t t1, t2, t3;

    pthread_create(&t1, NULL, EncodingThread, NULL);
    pthread_create(&t2, NULL, BufferingThread, NULL);
    pthread_create(&t3, NULL, SessionThread, NULL);

    sleep(SIMULATION_TIME);

    /* Signal threads to terminate gracefully */
    pthread_cancel(t1);
    pthread_cancel(t2);
    pthread_cancel(t3);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);

    printf("\n=====================================\n");
    printf("SAFE EXECUTION SUMMARY\n");
    printf("=====================================\n");

    printf("Frames written    : %d\n", shared_buffer.total_written);
    printf("Frames read       : %d\n", shared_buffer.total_read);
    printf("Buffer corruption : %d\n", shared_buffer.corruption);

    printf("\nViewer count      : %d\n", shared_session.viewer_count);
    printf("Max viewers       : %d\n", shared_session.max_viewers);
    printf("Stream state      : %s\n", shared_session.stream_state);

    return 0;
}


#include <pthread.h>
#include <stdio.h>

int frame_count = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void* SafeLogic(void* p) {
    int is_producer = (int)(long)p;
    
    for (int i = 0; i < 10000; i++) {
        pthread_mutex_lock(&mutex);
        
        while (frame_count == (is_producer ? 10 : 0))
            pthread_cond_wait(&cond, &mutex);
        
        int tmp = frame_count;
        frame_count = is_producer ? tmp + 1 : tmp - 1;
        
        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

int main() {
    pthread_t t[2];
    
    pthread_create(&t[0], NULL, SafeLogic, (void*)(long)1);
    pthread_create(&t[1], NULL, SafeLogic, (void*)(long)0);
    
    pthread_join(t[0], NULL);
    pthread_join(t[1], NULL);

    printf("Expected: 0 | Actual: %d\n", frame_count);
    
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);
    return 0;
}