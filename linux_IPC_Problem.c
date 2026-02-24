#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

#define BUFFER_SIZE 4096
#define NUM_FRAMES 200
#define STREAM_DELAY_MS 70      // slow streaming process
#define ENCODING_DELAY_MS 30    // simulate encoding work
#define SHARED_BUFFER_CAPACITY 2 // very small buffer to force contention

typedef struct {
    unsigned char data[BUFFER_SIZE];
    int valid;  // 1 = valid frame, 0 = corrupted
} Frame;

typedef struct {
    Frame buffer[SHARED_BUFFER_CAPACITY];
    int head; 
    int tail; 
    int count;
    pthread_mutex_t lock;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} CircularBuffer;

typedef struct {
    double blockingTime[NUM_FRAMES];
    double latency[NUM_FRAMES];
    int framesReceived;
    int framesDropped;
} Stats;

Stats stats;
CircularBuffer circBuffer;

// Initialize circular buffer
void initBuffer(CircularBuffer* buf) {
    buf->head = 0;
    buf->tail = 0;
    buf->count = 0;
    pthread_mutex_init(&buf->lock, NULL);
    pthread_cond_init(&buf->not_full, NULL);
    pthread_cond_init(&buf->not_empty, NULL);
}

// Return wall-clock time in seconds
double getTimeSec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

void* EncodingThread(void* arg) {
    srand(time(NULL));
    double startAll = getTimeSec();

    for (int i = 0; i < NUM_FRAMES; i++) {
        Frame frame;
        memset(frame.data, i % 256, BUFFER_SIZE);
        frame.valid = 1;

        // Randomly corrupt 10% of frames
        if (rand() % 100 < 10) frame.valid = 0;

        double startBlock = getTimeSec();

        pthread_mutex_lock(&circBuffer.lock);
        while (circBuffer.count == SHARED_BUFFER_CAPACITY) {
            // buffer full → simulate blocking
            pthread_cond_wait(&circBuffer.not_full, &circBuffer.lock);
        }

        // Write frame
        circBuffer.buffer[circBuffer.head] = frame;
        circBuffer.head = (circBuffer.head + 1) % SHARED_BUFFER_CAPACITY;
        circBuffer.count++;

        pthread_cond_signal(&circBuffer.not_empty);
        pthread_mutex_unlock(&circBuffer.lock);

        double endBlock = getTimeSec();
        stats.blockingTime[i] = endBlock - startBlock;
        stats.latency[i] = stats.blockingTime[i];

        // Simulate encoding delay
        usleep(ENCODING_DELAY_MS * 1000);
    }

    double endAll = getTimeSec();
    double totalTime = endAll - startAll;

    double avgBlocking = 0.0, avgLatency = 0.0;
    for (int i = 0; i < NUM_FRAMES; i++) {
        avgBlocking += stats.blockingTime[i];
        avgLatency += stats.latency[i];
    }
    avgBlocking /= NUM_FRAMES;
    avgLatency /= NUM_FRAMES;

    printf("\n--- IPC Statistics (Encoding) ---\n");
    printf("Total frames attempted: %d\n", NUM_FRAMES);
    printf("Frames dropped: %d\n", stats.framesDropped);
    printf("Frames delivered: %d\n", NUM_FRAMES - stats.framesDropped);
    printf("Total time: %.4f sec\n", totalTime);
    printf("Average blocking per frame: %.4f sec\n", avgBlocking);
    printf("Average latency per frame: %.4f sec\n", avgLatency);
    printf("Effective FPS: %.2f\n", (NUM_FRAMES - stats.framesDropped)/totalTime);

    return NULL;
}

void* StreamingThread(void* arg) {
    for (int i = 0; i < NUM_FRAMES; i++) {
        pthread_mutex_lock(&circBuffer.lock);
        while (circBuffer.count == 0) {
            pthread_cond_wait(&circBuffer.not_empty, &circBuffer.lock);
        }

        Frame frame = circBuffer.buffer[circBuffer.tail];
        circBuffer.tail = (circBuffer.tail + 1) % SHARED_BUFFER_CAPACITY;
        circBuffer.count--;

        pthread_cond_signal(&circBuffer.not_full);
        pthread_mutex_unlock(&circBuffer.lock);

        if (!frame.valid) {
            stats.framesDropped++;
            printf("[Streaming] Frame %d received (CORRUPTED)\n", i);
        } else {
            stats.framesReceived++;
            printf("[Streaming] Frame %d received\n", i);
        }

        usleep(STREAM_DELAY_MS * 1000); // simulate slow processing
    }

    return NULL;
}

int main() {
    stats.framesDropped = 0;
    stats.framesReceived = 0;
    initBuffer(&circBuffer);

    pthread_t encoder, streamer;
    pthread_create(&encoder, NULL, EncodingThread, NULL);
    pthread_create(&streamer, NULL, StreamingThread, NULL);

    pthread_join(encoder, NULL);
    pthread_join(streamer, NULL);

    printf("\nFinal stats: %d frames received, %d frames dropped\n",
           stats.framesReceived, stats.framesDropped);
    printf("\nDemo finished.\n");

    return 0;
}










