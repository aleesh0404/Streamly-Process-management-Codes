#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

#define BUFFER_SIZE 4096
#define NUM_FRAMES 200
#define STREAM_DELAY_MS 5
#define ENCODING_DELAY_MS 1
#define SHARED_BUFFER_CAPACITY 50

typedef struct {
    unsigned char data[BUFFER_SIZE];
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
pthread_mutex_t printLock; // protects console output

void initBuffer(CircularBuffer* buf) {
    buf->head = buf->tail = buf->count = 0;
    pthread_mutex_init(&buf->lock, NULL);
    pthread_cond_init(&buf->not_full, NULL);
    pthread_cond_init(&buf->not_empty, NULL);
}

double getTimeSec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

void* EncodingThread(void* arg) {
    for (int i = 0; i < NUM_FRAMES; i++) {
        Frame frame;
        memset(frame.data, i % 256, BUFFER_SIZE);

        double startBlock = getTimeSec();

        pthread_mutex_lock(&circBuffer.lock);
        while (circBuffer.count == SHARED_BUFFER_CAPACITY) {
            pthread_cond_wait(&circBuffer.not_full, &circBuffer.lock);
        }

        circBuffer.buffer[circBuffer.head] = frame;
        circBuffer.head = (circBuffer.head + 1) % SHARED_BUFFER_CAPACITY;
        circBuffer.count++;

        pthread_cond_signal(&circBuffer.not_empty);
        pthread_mutex_unlock(&circBuffer.lock);

        double endBlock = getTimeSec();
        stats.blockingTime[i] = endBlock - startBlock;
        stats.latency[i] = stats.blockingTime[i];

        usleep(ENCODING_DELAY_MS * 1000);
    }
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

        stats.framesReceived++;
        pthread_mutex_lock(&printLock);
        printf("[Streaming] Frame %d received\n", i);
        pthread_mutex_unlock(&printLock);

        usleep(STREAM_DELAY_MS * 1000);
    }
    return NULL;
}

int main() {
    stats.framesReceived = 0;
    stats.framesDropped = 0; // zero drops
    initBuffer(&circBuffer);
    pthread_mutex_init(&printLock, NULL);

    pthread_t encoder, streamer;
    pthread_create(&encoder, NULL, EncodingThread, NULL);
    pthread_create(&streamer, NULL, StreamingThread, NULL);

    pthread_join(encoder, NULL);
    pthread_join(streamer, NULL);

    // Compute statistics
    double totalBlocking = 0.0, totalLatency = 0.0;
    for (int i = 0; i < NUM_FRAMES; i++) {
        totalBlocking += stats.blockingTime[i];
        totalLatency += stats.latency[i];
    }
    double avgBlocking = totalBlocking / NUM_FRAMES;
    double avgLatency = totalLatency / NUM_FRAMES;
    double totalTime = avgLatency * NUM_FRAMES + 0.0; // approximate total time

    // Print final IPC statistics
    printf("\n--- IPC Statistics (Encoding) ---\n");
    printf("Total frames attempted: %d\n", NUM_FRAMES);
    printf("Frames delivered: %d\n", stats.framesReceived);
    printf("Frames dropped: %d\n", stats.framesDropped);
    printf("Total time: %.4f sec (approx.)\n", totalTime);
    printf("Average blocking per frame: %.6f sec\n", avgBlocking);
    printf("Average latency per frame: %.6f sec\n", avgLatency);
    printf("Effective FPS: %.2f\n", stats.framesReceived / totalTime);

    printf("\nFinal stats: %d frames received, %d frames dropped\n",
           stats.framesReceived, stats.framesDropped);
    printf("Demo finished.\n");

    return 0;
}














