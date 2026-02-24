

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <limits.h>

// ============================================================================
// WINDOWS KERNEL CONSTANTS
// ============================================================================
#define NUM_PROCESSES 6
#define TIME_QUANTUM 4                  // milliseconds
#define WINDOWS_CONTEXT_SWITCH 8.5      // microseconds
#define WINDOWS_SCHED_JITTER 1.2        // milliseconds
#define WINDOWS_INTERRUPT_LATENCY 45    // microseconds
#define WINDOWS_IPC_THROUGHPUT 0.9      // GB/s

// Critical performance thresholds
#define MAX_LATENCY_THRESHOLD 50        // ms (P1: Live encoding)
#define MAX_JITTER_THRESHOLD 30         // ms (P2: Buffering)
#define FRAME_TIME_MS 33.33             // 30 FPS video frame time

// Console colors for Windows
#define COLOR_RESET 7
#define COLOR_TITLE 11      // Cyan
#define COLOR_CRITICAL 12   // Red (P1, P2)
#define COLOR_HIGH 14       // Yellow (P3, P5, P6)
#define COLOR_LOW 10        // Green (P4)
#define COLOR_GRAY 8        // Dark Gray (for empty queues)

// Maximum priority levels and events
#define MAX_PRIORITY_LEVELS 3
#define MAX_EVENTS 100

// ============================================================================
// PROCESS STRUCTURE (Extended for PRR)
// ============================================================================
typedef struct {
    int pid;
    char description[60];
    char key_metric[40];
    char impact[100];
    int arrival_time;
    int burst_time;
    int priority;           // 1=highest, 3=lowest
    
    // Scheduling results
    int start_time;
    int completion_time;
    int turnaround_time;
    int waiting_time;
    int response_time;
    
    // PRR-specific fields
    int remaining_burst;
    int executed;           // 0=not started, 1=in progress, 2=completed
    int first_execution;    // Flag for response time calculation
    
    // Performance metrics
    double actual_latency;
    double actual_jitter;
    double actual_response;
    double actual_delay;
    
    // QoE metrics
    int frames_dropped;
    int buffering_events;
    double qoe_score;
    
    // Windows overhead tracking
    int context_switches;
    double total_overhead_ms;
} Process;

// ============================================================================
// PRIORITY QUEUE STRUCTURE
// ============================================================================
typedef struct {
    int queue[50];          // Circular buffer for process indices
    int front;
    int rear;
    int size;
    int priority_level;     // 1, 2, or 3
} PriorityQueue;

// ============================================================================
// QUEUE EVENT STRUCTURE (For consolidated table)
// ============================================================================
typedef struct {
    int time;
    char event[60];
    char prio1_state[30];   // Comma-separated PIDs in Priority 1 queue
    char prio2_state[30];   // Comma-separated PIDs in Priority 2 queue
    char prio3_state[30];   // Comma-separated PIDs in Priority 3 queue
} QueueEvent;

// ============================================================================
// PERFORMANCE RESULTS STRUCTURE
// ============================================================================
typedef struct {
    char algorithm[50];
    double avg_turnaround;
    double avg_waiting;
    double avg_response;
    int total_context_switches;
    double total_overhead_ms;
    double p1_encoding_latency;
    double p2_buffering_jitter;
    int total_frames_dropped;
    int total_buffering_events;
    double overall_qoe;
    QueueEvent events[MAX_EVENTS];
    int event_count;
} PerformanceResult;

// ============================================================================
// FUNCTION PROTOTYPES
// ============================================================================
void setConsoleColor(int color);
void clearScreen();
void displayHeader();
void displayScenario();
void loadProcessData(Process processes[]);
void displayProcessTable(Process processes[]);
void displayMetricsTable();
void simulatePRR(Process processes[], PerformanceResult *result);
void applyWindowsOverhead(Process *process);
void calculateStreamingMetrics(Process *process, int completion_time);
double estimateQoE(Process *process);
void displaySchedulingResults(Process processes[], PerformanceResult *result);
void displayPerformanceAnalysis(Process processes[], PerformanceResult *result);
void displayGanttChart(int time_slots[], int process_ids[], int count, int total_time);
void displayQueueEvolutionTable(PerformanceResult *result);
void pauseForUser();
void displayWindowsCharacteristicsPRR();
int findHighestPriorityQueue(PriorityQueue queues[]);
int dequeueProcess(PriorityQueue *queue);
void enqueueProcess(PriorityQueue *queue, int process_index);
void addQueueEvent(PerformanceResult *result, int time, const char *event, 
                   PriorityQueue queues[]);

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    SetConsoleOutputCP(65001);
    
    Process processes[NUM_PROCESSES];
    PerformanceResult result;
    int choice;
    
    SetConsoleTitle("Streamly Backend - Priority Round Robin (Windows)");
    
    clearScreen();
    displayHeader();
    displayScenario();
    
    loadProcessData(processes);
    
    while (1) {
        printf("\n");
        setConsoleColor(COLOR_TITLE);
        printf("+--------------------------------------------------------------+\n");
        printf("|                     MAIN MENU - WINDOWS PLATFORM             |\n");
        printf("+--------------------------------------------------------------+\n");
        setConsoleColor(COLOR_RESET);
        
        printf("\n1. Display Process Table (Table 8)\n");
        printf("2. Display Performance Metrics (Table 10)\n");
        printf("3. Run Priority Round Robin Simulation\n");
        printf("4. Display Windows PRR Characteristics\n");
        printf("5. Exit Program\n");
        
        setConsoleColor(COLOR_TITLE);
        printf("\nEnter your choice (1-5): ");
        setConsoleColor(COLOR_RESET);
        scanf("%d", &choice);
        while (getchar() != '\n');
        
        clearScreen();
        
        switch (choice) {
            case 1:
                displayProcessTable(processes);
                break;
                
            case 2:
                displayMetricsTable();
                break;
                
            case 3:
                printf("\n");
                setConsoleColor(COLOR_TITLE);
                printf("+--------------------------------------------------------------+\n");
                printf("|      PRIORITY ROUND ROBIN SCHEDULING - WINDOWS               |\n");
                printf("|        Time Quantum: %d ms | Priority Levels: 3             |\n", TIME_QUANTUM);
                printf("+--------------------------------------------------------------+\n");
                setConsoleColor(COLOR_RESET);
                
                loadProcessData(processes);
                simulatePRR(processes, &result);
                displaySchedulingResults(processes, &result);
                displayQueueEvolutionTable(&result);  // SINGLE CONSOLIDATED TABLE
                displayPerformanceAnalysis(processes, &result);
                break;
                
            case 4:
                displayWindowsCharacteristicsPRR();
                break;
                
            case 5:
                setConsoleColor(COLOR_TITLE);
                printf("\nThank you for using Streamly Scheduling Simulator!\n");
                printf("Windows Priority Round Robin Analysis Complete.\n");
                setConsoleColor(COLOR_RESET);
                return 0;
                
            default:
                setConsoleColor(COLOR_CRITICAL);
                printf("\nInvalid choice! Please enter 1-5.\n");
                setConsoleColor(COLOR_RESET);
        }
        
        if (choice != 5) {
            pauseForUser();
            clearScreen();
        }
    }
    
    return 0;
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================
void setConsoleColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void clearScreen() {
    system("cls");
}

void pauseForUser() {
    setConsoleColor(COLOR_HIGH);
    printf("\n\nPress Enter to continue...");
    setConsoleColor(COLOR_RESET);
    getchar();
}

// ============================================================================
// DISPLAY FUNCTIONS
// ============================================================================
void displayHeader() {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|   STREAMLY BACKEND - PRIORITY ROUND ROBIN SIMULATOR         |\n");
    printf("|        WINDOWS EDITION WITH CONSOLIDATED QUEUE TABLE         |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nTime Quantum: %d ms | Priority Levels: 3 | Context Switch: %.1fus\n\n",
           TIME_QUANTUM, WINDOWS_CONTEXT_SWITCH);
}

void displayScenario() {
    setConsoleColor(COLOR_HIGH);
    printf("COMPANY SCENARIO: Streamly Video Streaming Platform\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Priority Round Robin combines priority enforcement with fairness:\n");
    printf("• Priority 1 (P1/P2): ALWAYS executes first - no starvation\n");
    printf("• Priority 2 (P3/P5/P6): Executes when Priority 1 empty\n");
    printf("• Priority 3 (P4): Background task - runs only when higher queues empty\n");
    printf("• Round Robin within each level prevents monopolization\n\n");
}

void displayWindowsCharacteristicsPRR() {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|      WINDOWS PRIORITY ROUND ROBIN CHARACTERISTICS            |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nMulti-Level Queue Architecture:\n");
    printf("--------------------------------------------------------------\n");
    printf("Priority 1 Queue (Critical): P1, P2\n");
    printf("Priority 2 Queue (Interactive): P3, P5, P6\n");
    printf("Priority 3 Queue (Background): P4\n\n");
    
    printf("Windows Overhead Impact:\n");
    printf("• Highest context switch frequency of all algorithms\n");
    printf("• 8.5µs overhead per switch + 1.2ms jitter for P2\n");
    printf("• BUT critical tasks NEVER starve behind lower priority work\n");
}

// ============================================================================
// PROCESS DATA MANAGEMENT
// ============================================================================
void loadProcessData(Process processes[]) {
    // P1: Live video encoding service (Priority 1)
    processes[0].pid = 1;
    strcpy(processes[0].description, "Live video encoding service");
    processes[0].arrival_time = 0;
    processes[0].burst_time = 12;
    processes[0].priority = 1;
    processes[0].remaining_burst = 12;
    processes[0].executed = 0;
    processes[0].first_execution = 1;
    
    // P2: Video buffering and stream delivery (Priority 1)
    processes[1].pid = 2;
    strcpy(processes[1].description, "Video buffering and stream delivery");
    processes[1].arrival_time = 1;
    processes[1].burst_time = 8;
    processes[1].priority = 1;
    processes[1].remaining_burst = 8;
    processes[1].executed = 0;
    processes[1].first_execution = 1;
    
    // P3: Streaming session management service (Priority 2)
    processes[2].pid = 3;
    strcpy(processes[2].description, "Streaming session management service");
    processes[2].arrival_time = 2;
    processes[2].burst_time = 5;
    processes[2].priority = 2;
    processes[2].remaining_burst = 5;
    processes[2].executed = 0;
    processes[2].first_execution = 1;
    
    // P4: Analytics and reporting service (Priority 3)
    processes[3].pid = 4;
    strcpy(processes[3].description, "Analytics and reporting service");
    processes[3].arrival_time = 3;
    processes[3].burst_time = 6;
    processes[3].priority = 3;
    processes[3].remaining_burst = 6;
    processes[3].executed = 0;
    processes[3].first_execution = 1;
    
    // P5: Content ingestion & format validation (Priority 2)
    processes[4].pid = 5;
    strcpy(processes[4].description, "Content ingestion & format validation");
    processes[4].arrival_time = 4;
    processes[4].burst_time = 7;
    processes[4].priority = 2;
    processes[4].remaining_burst = 7;
    processes[4].executed = 0;
    processes[4].first_execution = 1;
    
    // P6: User authentication & access control (Priority 2)
    processes[5].pid = 6;
    strcpy(processes[5].description, "User authentication & access control");
    processes[5].arrival_time = 5;
    processes[5].burst_time = 4;
    processes[5].priority = 2;
    processes[5].remaining_burst = 4;
    processes[5].executed = 0;
    processes[5].first_execution = 1;
    
    // Initialize scheduling fields
    for (int i = 0; i < NUM_PROCESSES; i++) {
        processes[i].start_time = -1;
        processes[i].completion_time = 0;
        processes[i].turnaround_time = 0;
        processes[i].waiting_time = 0;
        processes[i].response_time = -1;
        
        processes[i].actual_latency = 0;
        processes[i].actual_jitter = 0;
        processes[i].actual_response = 0;
        processes[i].actual_delay = 0;
        
        processes[i].frames_dropped = 0;
        processes[i].buffering_events = 0;
        processes[i].qoe_score = 100.0;
        
        processes[i].context_switches = 0;
        processes[i].total_overhead_ms = 0.0;
    }
}

void displayProcessTable(Process processes[]) {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|                TABLE 8: PROCESS PARAMETERS                   |\n");
    printf("|           Lower priority number = Higher priority            |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-40s %-12s %-10s %-8s\n", 
           "PID", "Description", "Arrival(ms)", "Burst(ms)", "Priority");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (processes[i].priority == 1) setConsoleColor(COLOR_CRITICAL);
        else if (processes[i].priority == 2) setConsoleColor(COLOR_HIGH);
        else setConsoleColor(COLOR_LOW);
        
        printf("P%-3d %-40s %-12d %-10d %-8d\n",
               processes[i].pid,
               processes[i].description,
               processes[i].arrival_time,
               processes[i].burst_time,
               processes[i].priority);
    }
    setConsoleColor(COLOR_RESET);
    printf("\n");
}

void displayMetricsTable() {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|           TABLE 10: PERFORMANCE METRICS & IMPACT             |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-40s %-30s %-40s\n", 
           "Process", "Key Metric", "Impact in Streamly Scenario");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    setConsoleColor(COLOR_CRITICAL);
    printf("%-40s %-30s %-40s\n",
           "Live video encoding and streaming",
           "End-to-end processing latency",
           "Higher latency causes visible delay and dropped frames");
    
    printf("%-40s %-30s %-40s\n",
           "Video buffering and delivery",
           "Scheduling and I/O jitter",
           "High jitter leads to unstable playback and buffering");
    
    setConsoleColor(COLOR_HIGH);
    printf("%-40s %-30s %-40s\n",
           "Streaming session management",
           "Response time",
           "Delays affect stream start and session stability");
    
    setConsoleColor(COLOR_LOW);
    printf("%-40s %-30s %-40s\n",
           "Analytics and reporting service",
           "Task completion delay",
           "Background task; tolerates higher delay");
    
    setConsoleColor(COLOR_RESET);
    printf("\n");
}

// ============================================================================
// WINDOWS OVERHEAD SIMULATION (PRR-specific)
// ============================================================================
void applyWindowsOverhead(Process *process) {
    // Context switch overhead on EVERY quantum switch AND priority level switch
    process->context_switches = 1;
    process->total_overhead_ms += WINDOWS_CONTEXT_SWITCH / 1000.0;
    
    // P2 gets full jitter penalty on each execution slice (critical for buffering)
    if (process->pid == 2) {
        process->total_overhead_ms += WINDOWS_SCHED_JITTER;
    }
    
    // Interrupt latency on each context switch
    process->total_overhead_ms += WINDOWS_INTERRUPT_LATENCY / 1000.0;
}

// ============================================================================
// STREAMING METRICS CALCULATION
// ============================================================================
void calculateStreamingMetrics(Process *process, int completion_time) {
    switch (process->pid) {
        case 1:  // Live video encoding
            process->actual_latency = process->waiting_time * 1.0 + 
                                      process->total_overhead_ms * 2.2;
            if (process->actual_latency > FRAME_TIME_MS) {
                process->frames_dropped = (int)(process->actual_latency / FRAME_TIME_MS * 1.1);
            }
            break;
            
        case 2:  // Video buffering
            process->actual_jitter = process->waiting_time * 0.7 + 
                                     process->total_overhead_ms * 1.8 +
                                     WINDOWS_SCHED_JITTER;
            if (process->actual_jitter > 10) {
                process->buffering_events = (int)(process->actual_jitter / 13);
            }
            break;
            
        case 3:  // Streaming management
            process->actual_response = process->response_time + 
                                       process->total_overhead_ms * 0.6;
            break;
            
        case 4:  // Analytics service
            process->actual_delay = process->waiting_time + 
                                    process->total_overhead_ms;
            break;
    }
    
    process->qoe_score = estimateQoE(process);
}

double estimateQoE(Process *process) {
    double qoe = 100.0;
    
    switch (process->pid) {
        case 1:
            if (process->actual_latency > MAX_LATENCY_THRESHOLD) qoe -= 48;
            else if (process->actual_latency > 30) qoe -= 29;
            else if (process->actual_latency > 15) qoe -= 15;
            if (process->frames_dropped > 0) qoe -= (process->frames_dropped * 9);
            break;
            
        case 2:
            if (process->actual_jitter > MAX_JITTER_THRESHOLD) qoe -= 39;
            else if (process->actual_jitter > 20) qoe -= 25;
            else if (process->actual_jitter > 10) qoe -= 13;
            if (process->buffering_events > 0) qoe -= (process->buffering_events * 17);
            break;
            
        case 3:
            if (process->response_time > 20) qoe -= 19;
            else if (process->response_time > 10) qoe -= 10;
            break;
            
        case 4:
            if (process->waiting_time > 50) qoe -= 7;
            break;
    }
    
    qoe -= 8.0;  // PRR has highest overhead due to frequent context switches
    
    if (qoe < 0) qoe = 0;
    if (qoe > 100) qoe = 100;
    return qoe;
}

// ============================================================================
// QUEUE EVENT TRACKING (For consolidated table)
// ============================================================================
void buildQueueState(PriorityQueue *queue, char *state_str) {
    if (queue->size == 0) {
        strcpy(state_str, "[]");
        return;
    }
    
    state_str[0] = '\0';
    strcat(state_str, "[");
    
    for (int i = 0; i < queue->size; i++) {
        int idx = queue->queue[(queue->front + i) % 50];
        char pid_str[5];
        sprintf(pid_str, "P%d", idx + 1);  // +1 because process indices are 0-based
        strcat(state_str, pid_str);
        if (i < queue->size - 1) strcat(state_str, ",");
    }
    strcat(state_str, "]");
}

void addQueueEvent(PerformanceResult *result, int time, const char *event, 
                   PriorityQueue queues[]) {
    if (result->event_count >= MAX_EVENTS) return;
    
    result->events[result->event_count].time = time;
    strncpy(result->events[result->event_count].event, event, 59);
    result->events[result->event_count].event[59] = '\0';
    
    buildQueueState(&queues[0], result->events[result->event_count].prio1_state);
    buildQueueState(&queues[1], result->events[result->event_count].prio2_state);
    buildQueueState(&queues[2], result->events[result->event_count].prio3_state);
    
    result->event_count++;
}

// ============================================================================
// PRIORITY QUEUE OPERATIONS
// ============================================================================
int findHighestPriorityQueue(PriorityQueue queues[]) {
    // Always check Priority 1 first, then 2, then 3
    if (queues[0].size > 0) return 0;  // Priority 1 queue index
    if (queues[1].size > 0) return 1;  // Priority 2 queue index
    if (queues[2].size > 0) return 2;  // Priority 3 queue index
    return -1;  // All queues empty
}

int dequeueProcess(PriorityQueue *queue) {
    if (queue->size == 0) return -1;
    
    int process_index = queue->queue[queue->front];
    queue->front = (queue->front + 1) % 50;
    queue->size--;
    return process_index;
}

void enqueueProcess(PriorityQueue *queue, int process_index) {
    queue->queue[queue->rear] = process_index;
    queue->rear = (queue->rear + 1) % 50;
    queue->size++;
}

// ============================================================================
// CONSOLIDATED QUEUE EVOLUTION TABLE DISPLAY
// ============================================================================
void displayQueueEvolutionTable(PerformanceResult *result) {
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("+-----------------------------------------------------------------------+\n");
    printf("|          PRIORITY QUEUE EVOLUTION TABLE - PRIORITY RR                |\n");
    printf("|   Shows complete timeline of all three priority queues               |\n");
    printf("+-----------------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-6s %-28s %-18s %-18s %-18s\n", 
           "Time", "Event", "Priority 1", "Priority 2", "Priority 3");
    setConsoleColor(COLOR_RESET);
    printf("-----------------------------------------------------------------------\n");
    
    for (int i = 0; i < result->event_count; i++) {
        // Color code time column based on event type
        if (strstr(result->events[i].event, "COMPLETED")) {
            setConsoleColor(COLOR_LOW);
        } else if (strstr(result->events[i].event, "PREEMPTED") || 
                   strstr(result->events[i].event, "ARRIVED")) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_RESET);
        }
        
        printf("%-6d %-28s ", result->events[i].time, result->events[i].event);
        
        // Color code Priority 1 queue (critical processes)
        if (strcmp(result->events[i].prio1_state, "[]") != 0) {
            setConsoleColor(COLOR_CRITICAL);
        } else {
            setConsoleColor(COLOR_GRAY);
        }
        printf("%-18s ", result->events[i].prio1_state);
        setConsoleColor(COLOR_RESET);
        
        // Color code Priority 2 queue (interactive processes)
        if (strcmp(result->events[i].prio2_state, "[]") != 0) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_GRAY);
        }
        printf("%-18s ", result->events[i].prio2_state);
        setConsoleColor(COLOR_RESET);
        
        // Color code Priority 3 queue (background processes)
        if (strcmp(result->events[i].prio3_state, "[]") != 0) {
            setConsoleColor(COLOR_LOW);
        } else {
            setConsoleColor(COLOR_GRAY);
        }
        printf("%-18s\n", result->events[i].prio3_state);
        setConsoleColor(COLOR_RESET);
    }
    
    printf("-----------------------------------------------------------------------\n\n");
}

// ============================================================================
// PRIORITY ROUND ROBIN SCHEDULING ALGORITHM
// ============================================================================
void simulatePRR(Process processes[], PerformanceResult *result) {
    int current_time = 0;
    int gantt_times[500], gantt_pids[500], gantt_count = 0;
    int completed_count = 0;
    
    // Initialize three priority queues (index 0 = Priority 1, index 1 = Priority 2, index 2 = Priority 3)
    PriorityQueue queues[MAX_PRIORITY_LEVELS];
    for (int i = 0; i < MAX_PRIORITY_LEVELS; i++) {
        queues[i].front = 0;
        queues[i].rear = 0;
        queues[i].size = 0;
        queues[i].priority_level = i + 1;  // 1, 2, or 3
    }
    
    // Initialize result structure
    result->event_count = 0;
    strcpy(result->algorithm, "Priority Round Robin (Windows, Quantum=4ms)");
    
    // Add initial process (P1 arrives at time 0) to Priority 1 queue
    enqueueProcess(&queues[0], 0);
    addQueueEvent(result, current_time, "P1 ARRIVED", queues);
    
    printf("\nPriority Round Robin Execution Sequence:\n");
    printf("---------------------------------------------------------------\n");
    
    while (completed_count < NUM_PROCESSES) {
        // Add newly arrived processes to their respective priority queues
        for (int i = 0; i < NUM_PROCESSES; i++) {
            if (processes[i].executed < 2 && 
                processes[i].arrival_time <= current_time &&
                processes[i].executed == 0) {
                
                // Determine which queue based on priority
                int queue_index = processes[i].priority - 1;  // Priority 1 → index 0
                
                // Check if already in queue
                int in_queue = 0;
                for (int j = 0; j < queues[queue_index].size; j++) {
                    if (queues[queue_index].queue[(queues[queue_index].front + j) % 50] == i) {
                        in_queue = 1;
                        break;
                    }
                }
                
                if (!in_queue) {
                    enqueueProcess(&queues[queue_index], i);
                    processes[i].executed = 1;  // Mark as tracked
                    
                    char event_msg[60];
                    sprintf(event_msg, "P%d ARRIVED (Prio %d)", processes[i].pid, processes[i].priority);
                    addQueueEvent(result, current_time, event_msg, queues);
                }
            }
        }
        
        // Find highest priority non-empty queue
        int queue_index = findHighestPriorityQueue(queues);
        
        // Handle idle CPU
        if (queue_index == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < NUM_PROCESSES; i++) {
                if (processes[i].executed < 2 && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            current_time = next_arrival;
            continue;
        }
        
        // Dequeue process from selected priority queue
        int current_idx = dequeueProcess(&queues[queue_index]);
        Process *p = &processes[current_idx];
        
        // Record start time and response time on first execution
        if (p->first_execution) {
            p->start_time = current_time;
            p->response_time = current_time - p->arrival_time;
            p->first_execution = 0;
        }
        
        // Apply Windows overhead (context switch)
        applyWindowsOverhead(p);
        
        // Calculate time slice (quantum or remaining burst)
        int time_slice = (p->remaining_burst < TIME_QUANTUM) ? 
                         p->remaining_burst : TIME_QUANTUM;
        
        // Execute process
        for (int j = 0; j < time_slice; j++) {
            gantt_times[gantt_count] = current_time + j;
            gantt_pids[gantt_count] = p->pid;
            gantt_count++;
        }
        current_time += time_slice;
        p->remaining_burst -= time_slice;
        
        // Add newly arrived processes during execution
        for (int i = 0; i < NUM_PROCESSES; i++) {
            if (processes[i].executed < 2 && 
                processes[i].arrival_time <= current_time &&
                processes[i].arrival_time > (current_time - time_slice) &&
                processes[i].arrival_time != (current_time - time_slice)) {
                
                int queue_index_new = processes[i].priority - 1;
                int in_queue = 0;
                for (int j = 0; j < queues[queue_index_new].size; j++) {
                    if (queues[queue_index_new].queue[(queues[queue_index_new].front + j) % 50] == i) {
                        in_queue = 1;
                        break;
                    }
                }
                if (!in_queue) {
                    enqueueProcess(&queues[queue_index_new], i);
                    processes[i].executed = 1;
                    
                    char event_msg[60];
                    sprintf(event_msg, "P%d ARRIVED (Prio %d)", processes[i].pid, processes[i].priority);
                    addQueueEvent(result, processes[i].arrival_time, event_msg, queues);
                }
            }
        }
        
        // Check completion
        if (p->remaining_burst == 0) {
            p->completion_time = current_time;
            p->turnaround_time = p->completion_time - p->arrival_time;
            p->waiting_time = p->turnaround_time - p->burst_time;
            p->executed = 2;  // Mark completed
            completed_count++;
            
            calculateStreamingMetrics(p, current_time);
            
            char event_msg[60];
            sprintf(event_msg, "P%d COMPLETED (TAT:%dms)", p->pid, p->turnaround_time);
            addQueueEvent(result, current_time, event_msg, queues);
        } else {
            // Re-enqueue to SAME priority queue (RR behavior within level)
            enqueueProcess(&queues[queue_index], current_idx);
            
            char event_msg[60];
            sprintf(event_msg, "P%d PREEMPTED (Rem:%dms)", p->pid, p->remaining_burst);
            addQueueEvent(result, current_time, event_msg, queues);
        }
    }
    
    // Display Gantt chart
    displayGanttChart(gantt_times, gantt_pids, gantt_count, current_time);
    
    // Calculate performance results
    result->avg_turnaround = 0;
    result->avg_waiting = 0;
    result->avg_response = 0;
    result->total_context_switches = 0;
    result->total_overhead_ms = 0;
    result->p1_encoding_latency = 0;
    result->p2_buffering_jitter = 0;
    result->total_frames_dropped = 0;
    result->total_buffering_events = 0;
    result->overall_qoe = 0;
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        result->avg_turnaround += processes[i].turnaround_time;
        result->avg_waiting += processes[i].waiting_time;
        result->avg_response += processes[i].response_time;
        result->total_context_switches += processes[i].context_switches;
        result->total_overhead_ms += processes[i].total_overhead_ms;
        result->overall_qoe += processes[i].qoe_score;
        
        if (processes[i].pid == 1) {
            result->p1_encoding_latency = processes[i].actual_latency;
            result->total_frames_dropped = processes[i].frames_dropped;
        } else if (processes[i].pid == 2) {
            result->p2_buffering_jitter = processes[i].actual_jitter;
            result->total_buffering_events = processes[i].buffering_events;
        }
    }
    
    result->avg_turnaround /= NUM_PROCESSES;
    result->avg_waiting /= NUM_PROCESSES;
    result->avg_response /= NUM_PROCESSES;
    result->overall_qoe /= NUM_PROCESSES;
}

// ============================================================================
// RESULTS DISPLAY
// ============================================================================
void displayGanttChart(int time_slots[], int process_ids[], int count, int total_time) {
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("GANTT CHART - Priority Round Robin Execution Timeline:\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    int i = 0;
    while (i < count) {
        int current_pid = process_ids[i];
        int block_length = 0;
        
        while (i < count && process_ids[i] == current_pid) {
            block_length++;
            i++;
        }
        
        if (current_pid == 1 || current_pid == 2) setConsoleColor(COLOR_CRITICAL);
        else if (current_pid == 3 || current_pid == 5 || current_pid == 6) setConsoleColor(COLOR_HIGH);
        else setConsoleColor(COLOR_LOW);
        
        printf("P%d", current_pid);
        for (int j = 0; j < block_length - 1; j++) printf("-");
        setConsoleColor(COLOR_RESET);
    }
    printf("\n");
    
    printf("0");
    for (int i = 1; i <= total_time; i++) {
        if (i % 5 == 0) {
            if (i < 10) printf("    %d", i);
            else if (i < 100) printf("   %d", i);
            else printf("  %d", i);
        }
    }
    printf("\n\n");
}

void displaySchedulingResults(Process processes[], PerformanceResult *result) {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|        SCHEDULING RESULTS - PRIORITY ROUND ROBIN             |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-35s %-8s %-8s %-8s %-8s %-8s\n",
           "PID", "Process", "Start", "Finish", "Wait", "TAT", "Resp");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    Process sorted[NUM_PROCESSES];
    memcpy(sorted, processes, sizeof(Process) * NUM_PROCESSES);
    for (int i = 0; i < NUM_PROCESSES - 1; i++) {
        for (int j = 0; j < NUM_PROCESSES - i - 1; j++) {
            if (sorted[j].pid > sorted[j + 1].pid) {
                Process temp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = temp;
            }
        }
    }
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (sorted[i].priority == 1) setConsoleColor(COLOR_CRITICAL);
        else if (sorted[i].priority == 2) setConsoleColor(COLOR_HIGH);
        else setConsoleColor(COLOR_LOW);
        
        printf("P%-3d %-35s %-8d %-8d %-8d %-8d %-8d\n",
               sorted[i].pid,
               sorted[i].description,
               sorted[i].start_time,
               sorted[i].completion_time,
               sorted[i].waiting_time,
               sorted[i].turnaround_time,
               sorted[i].response_time);
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("Average Performance Metrics:\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Average Waiting Time:     %.2f ms\n", result->avg_waiting);
    printf("Average Turnaround Time:  %.2f ms\n", result->avg_turnaround);
    printf("Average Response Time:    %.2f ms\n", result->avg_response);
    
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("Windows Platform Overhead:\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Total Context Switches:   %d\n", result->total_context_switches);
    printf("Context Switch Overhead:  %.3f ms (%.1f us each)\n", 
           result->total_context_switches * WINDOWS_CONTEXT_SWITCH / 1000.0,
           WINDOWS_CONTEXT_SWITCH);
    printf("Total Windows Overhead:   %.3f ms\n", result->total_overhead_ms);
    printf("Time Quantum:             %d ms\n", TIME_QUANTUM);
    printf("Priority Levels:          3 (Strict hierarchy enforced)\n");
}

void displayPerformanceAnalysis(Process processes[], PerformanceResult *result) {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|    TABLE 10 PERFORMANCE ANALYSIS - STREAMLY                  |\n");
    printf("|        PRIORITY ROUND ROBIN ON WINDOWS PLATFORM              |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-35s %-20s %-12s %-8s\n",
           "PID", "Process", "Key Metric", "Value", "QoE");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    Process sorted[NUM_PROCESSES];
    memcpy(sorted, processes, sizeof(Process) * NUM_PROCESSES);
    for (int i = 0; i < NUM_PROCESSES - 1; i++) {
        for (int j = 0; j < NUM_PROCESSES - i - 1; j++) {
            if (sorted[j].pid > sorted[j + 1].pid) {
                Process temp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = temp;
            }
        }
    }
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        double metric_value = 0;
        char metric_name[30];
        
        switch (sorted[i].pid) {
            case 1: strcpy(metric_name, "Latency (ms)"); metric_value = sorted[i].actual_latency; break;
            case 2: strcpy(metric_name, "Jitter (ms)"); metric_value = sorted[i].actual_jitter; break;
            case 3: strcpy(metric_name, "Response (ms)"); metric_value = sorted[i].actual_response; break;
            case 4: strcpy(metric_name, "Delay (ms)"); metric_value = sorted[i].actual_delay; break;
            default: strcpy(metric_name, "Wait Time (ms)"); metric_value = sorted[i].waiting_time; break;
        }
        
        if (sorted[i].priority == 1) setConsoleColor(COLOR_CRITICAL);
        else if (sorted[i].priority == 2) setConsoleColor(COLOR_HIGH);
        else setConsoleColor(COLOR_LOW);
        
        printf("P%-3d %-35s %-20s %-12.1f %-8.1f\n",
               sorted[i].pid,
               sorted[i].description,
               metric_name,
               metric_value,
               sorted[i].qoe_score);
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_CRITICAL);
    printf("CRITICAL PROCESS IMPACT ANALYSIS (PRR on Windows):\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    printf("P1 - Live Video Encoding (Priority 1):\n");
    printf("  • End-to-end Latency: %.1f ms\n", result->p1_encoding_latency);
    if (result->p1_encoding_latency > MAX_LATENCY_THRESHOLD) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: MODERATE LATENCY - Protected from starvation BUT\n");
        printf("    Windows overheads + frequent RR switches increase latency\n");
        printf("  • Estimated Frames Dropped: %d\n", result->total_frames_dropped);
    } else if (result->p1_encoding_latency > 30) {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: ACCEPTABLE LATENCY - Priority protection effective\n");
        printf("    RR within Priority 1 prevents monopolization by P1\n");
    } else {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: GOOD LATENCY - Optimal balance for real-time task\n");
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\nP2 - Video Buffering & Delivery (Priority 1):\n");
    printf("  • Scheduling Jitter: %.1f ms\n", result->p2_buffering_jitter);
    if (result->p2_buffering_jitter > MAX_JITTER_THRESHOLD) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: HIGH JITTER - Windows jitter + RR preemptions\n");
        printf("    BUT priority protection prevents starvation from P3-P6\n");
        printf("  • Estimated Buffering Events: %d\n", result->total_buffering_events);
    } else if (result->p2_buffering_jitter > 20) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: MODERATE JITTER - Acceptable for streaming\n");
    } else {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: LOW JITTER - Good playback experience\n");
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("Overall Quality of Experience (QoE): %.1f/100\n", result->overall_qoe);
    setConsoleColor(COLOR_RESET);
    printf("Priority Round Robin Tradeoffs on Windows:\n");
    printf("--------------------------------------------------------------\n");
    printf("✓ ELIMINATES starvation for critical P1/P2 (vs SJF)\n");
    printf("✓ Prevents monopolization within priority levels (vs pure Priority)\n");
    printf("✓ Critical tasks ALWAYS get CPU before lower priority tasks\n");
    printf("✗ Highest context switch overhead of all algorithms\n");
    printf("✗ Windows overheads amplify RR's switch frequency penalty\n");
    
    if (result->overall_qoe > 82) {
        setConsoleColor(COLOR_LOW);
        printf("\nWindows PRR Performance: GOOD - Balanced solution\n");
        printf("Recommended when both priority safety AND intra-level fairness matter\n");
    } else if (result->overall_qoe > 72) {
        setConsoleColor(COLOR_HIGH);
        printf("\nWindows PRR Performance: ACCEPTABLE - Functional compromise\n");
        printf("Better than SJF for critical tasks, but overheads remain significant\n");
    } else {
        setConsoleColor(COLOR_CRITICAL);
        printf("\nWindows PRR Performance: POOR - Overheads dominate benefits\n");
        printf("Consider Linux platform where lower overheads make PRR viable\n");
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_CRITICAL);
    printf("KEY INSIGHT:\n");
    setConsoleColor(COLOR_RESET);
    printf("PRR provides the SAFEST scheduling for critical workloads on Windows\n");
    printf("(no starvation risk), but Windows overheads prevent it from achieving\n");
    printf("the efficiency seen on Linux platforms. Best used when priority safety\n");
    printf("is more important than absolute performance.\n");
}






