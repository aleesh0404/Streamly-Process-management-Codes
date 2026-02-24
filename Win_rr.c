/*
 * ============================================================================
 * STREAMLY BACKEND - CPU SCHEDULING SIMULATOR (WINDOWS PLATFORM)
 * ============================================================================
 * 
 * ROUND ROBIN SCHEDULING ALGORITHM WITH READY QUEUE EVOLUTION TABLE
 * 
 * Windows Kernel Constants:
 * - Context Switch: 8.5µs (higher due to thread-based architecture)
 * - Scheduling Jitter: 1.2ms (additional variability)
 * - Interrupt Latency: 45µs 
 * - IPC Overhead: 0.9 GB/s throughput
 * - Time Quantum: 4ms (optimal for streaming workloads)
 * 
 * Company: Streamly
 * Scenario: Live video streaming platform with real-time processing requirements
 * Algorithm: Preemptive Round Robin Scheduling
 * Platform: Windows Server 2022
 * ============================================================================
 */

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

// Console colors for Windows (FIXED: Added COLOR_GRAY)
#define COLOR_RESET 7
#define COLOR_TITLE 11      // Cyan
#define COLOR_CRITICAL 12   // Red (P1, P2)
#define COLOR_HIGH 14       // Yellow (P3, P5, P6)
#define COLOR_LOW 10        // Green (P4)
#define COLOR_GRAY 8        // Dark Gray (for empty queue)

// Maximum events for ready queue table
#define MAX_EVENTS 50

// ============================================================================
// PROCESS STRUCTURE (Extended for RR)
// ============================================================================
typedef struct {
    int pid;
    char description[60];
    char key_metric[40];
    char impact[100];
    int arrival_time;
    int burst_time;
    int priority;
    
    // Scheduling results
    int start_time;
    int completion_time;
    int turnaround_time;
    int waiting_time;
    int response_time;
    
    // RR-specific fields
    int remaining_burst;    // Remaining CPU time needed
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
// READY QUEUE EVENT STRUCTURE
// ============================================================================
typedef struct {
    int time;
    char event[50];
    char queue_state[60];  // Compressed representation like "P1,P2,P4"
} QueueEvent;

// ============================================================================
// PERFORMANCE RESULTS STRUCTURE
// ============================================================================
typedef struct {
    char algorithm[40];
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
void simulateRR(Process processes[], PerformanceResult *result);
void applyWindowsOverhead(Process *process);
void calculateStreamingMetrics(Process *process, int completion_time);
double estimateQoE(Process *process);
void displaySchedulingResults(Process processes[], PerformanceResult *result);
void displayPerformanceAnalysis(Process processes[], PerformanceResult *result);
void displayGanttChart(int time_slots[], int process_ids[], int count, int total_time);
void displayReadyQueueEvolutionTable(PerformanceResult *result);
void pauseForUser();
void displayWindowsCharacteristicsRR();
void addQueueEvent(PerformanceResult *result, int time, const char *event, const char *queue_state);

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    SetConsoleOutputCP(65001);
    
    Process processes[NUM_PROCESSES];
    PerformanceResult result;
    int choice;
    
    SetConsoleTitle("Streamly Backend - Round Robin Scheduling (Windows)");
    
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
        printf("3. Run Round Robin Scheduling Simulation\n");
        printf("4. Display Windows RR Characteristics\n");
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
                printf("|          ROUND ROBIN SCHEDULING SIMULATION - WINDOWS         |\n");
                printf("|                    Time Quantum: %d ms                        |\n", TIME_QUANTUM);
                printf("+--------------------------------------------------------------+\n");
                setConsoleColor(COLOR_RESET);
                
                loadProcessData(processes);
                simulateRR(processes, &result);
                displaySchedulingResults(processes, &result);
                displayReadyQueueEvolutionTable(&result);  // SINGLE CONSOLIDATED TABLE
                displayPerformanceAnalysis(processes, &result);
                break;
                
            case 4:
                displayWindowsCharacteristicsRR();
                break;
                
            case 5:
                setConsoleColor(COLOR_TITLE);
                printf("\nThank you for using Streamly Scheduling Simulator!\n");
                printf("Windows Round Robin Analysis Complete.\n");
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
    printf("|      STREAMLY BACKEND - ROUND ROBIN SCHEDULING SIMULATOR    |\n");
    printf("|                  WINDOWS EDITION (Preemptive)                |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nTime Quantum: %d ms | Context Switch: %.1fus | Scheduling Jitter: %.1fms\n\n",
           TIME_QUANTUM, WINDOWS_CONTEXT_SWITCH, WINDOWS_SCHED_JITTER);
}

void displayScenario() {
    setConsoleColor(COLOR_HIGH);
    printf("COMPANY SCENARIO: Streamly Video Streaming Platform\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Round Robin provides FAIR CPU sharing among all processes.\n");
    printf("Critical for preventing starvation of long jobs (P1) that suffer\n");
    printf("under SJF, but introduces MORE context switches → higher overhead\n");
    printf("on Windows platforms.\n\n");
}

void displayWindowsCharacteristicsRR() {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|        WINDOWS ROUND ROBIN CHARACTERISTICS                   |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nTime Quantum: %d ms\n", TIME_QUANTUM);
    printf("--------------------------------------------------------------\n");
    printf("• Context Switches: Occur on EVERY quantum expiration\n");
    printf("• Preemption Overhead: State save/restore + cache pollution\n");
    printf("• Real-Time Impact:\n");
    printf("  - P1: Better fairness but higher total latency\n");
    printf("  - P2: Increased jitter from preemptions + Windows jitter\n");
    printf("  - P3/P6: Improved response time for interactive tasks\n");
}

// ============================================================================
// PROCESS DATA MANAGEMENT
// ============================================================================
void loadProcessData(Process processes[]) {
    // P1: Live video encoding service
    processes[0].pid = 1;
    strcpy(processes[0].description, "Live video encoding service");
    processes[0].arrival_time = 0;
    processes[0].burst_time = 12;
    processes[0].priority = 1;
    processes[0].remaining_burst = 12;
    processes[0].executed = 0;
    processes[0].first_execution = 1;
    
    // P2: Video buffering and stream delivery
    processes[1].pid = 2;
    strcpy(processes[1].description, "Video buffering and stream delivery");
    processes[1].arrival_time = 1;
    processes[1].burst_time = 8;
    processes[1].priority = 1;
    processes[1].remaining_burst = 8;
    processes[1].executed = 0;
    processes[1].first_execution = 1;
    
    // P3: Streaming session management service
    processes[2].pid = 3;
    strcpy(processes[2].description, "Streaming session management service");
    processes[2].arrival_time = 2;
    processes[2].burst_time = 5;
    processes[2].priority = 2;
    processes[2].remaining_burst = 5;
    processes[2].executed = 0;
    processes[2].first_execution = 1;
    
    // P4: Analytics and reporting service
    processes[3].pid = 4;
    strcpy(processes[3].description, "Analytics and reporting service");
    processes[3].arrival_time = 3;
    processes[3].burst_time = 6;
    processes[3].priority = 3;
    processes[3].remaining_burst = 6;
    processes[3].executed = 0;
    processes[3].first_execution = 1;
    
    // P5: Content ingestion & format validation
    processes[4].pid = 5;
    strcpy(processes[4].description, "Content ingestion & format validation");
    processes[4].arrival_time = 4;
    processes[4].burst_time = 7;
    processes[4].priority = 2;
    processes[4].remaining_burst = 7;
    processes[4].executed = 0;
    processes[4].first_execution = 1;
    
    // P6: User authentication & access control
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
// WINDOWS OVERHEAD SIMULATION (RR-specific)
// ============================================================================
void applyWindowsOverhead(Process *process) {
    // Context switch overhead on EVERY quantum switch
    process->context_switches = 1;
    process->total_overhead_ms += WINDOWS_CONTEXT_SWITCH / 1000.0;
    
    // P2 gets additional jitter penalty on each execution slice
    if (process->pid == 2) {
        process->total_overhead_ms += WINDOWS_SCHED_JITTER * 0.3;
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
            process->actual_latency = process->waiting_time * 1.2 + 
                                      process->total_overhead_ms * 2.5;
            if (process->actual_latency > FRAME_TIME_MS) {
                process->frames_dropped = (int)(process->actual_latency / FRAME_TIME_MS * 1.2);
            }
            break;
            
        case 2:  // Video buffering
            process->actual_jitter = process->waiting_time * 0.8 + 
                                     process->total_overhead_ms * 2.0 +
                                     WINDOWS_SCHED_JITTER;
            if (process->actual_jitter > 10) {
                process->buffering_events = (int)(process->actual_jitter / 12);
            }
            break;
            
        case 3:  // Streaming management
            process->actual_response = process->response_time + 
                                       process->total_overhead_ms * 0.7;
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
            if (process->actual_latency > MAX_LATENCY_THRESHOLD) qoe -= 45;
            else if (process->actual_latency > 30) qoe -= 28;
            else if (process->actual_latency > 15) qoe -= 14;
            if (process->frames_dropped > 0) qoe -= (process->frames_dropped * 9);
            break;
            
        case 2:
            if (process->actual_jitter > MAX_JITTER_THRESHOLD) qoe -= 38;
            else if (process->actual_jitter > 20) qoe -= 24;
            else if (process->actual_jitter > 10) qoe -= 12;
            if (process->buffering_events > 0) qoe -= (process->buffering_events * 16);
            break;
            
        case 3:
            if (process->response_time > 20) qoe -= 18;
            else if (process->response_time > 10) qoe -= 9;
            break;
            
        case 4:
            if (process->waiting_time > 50) qoe -= 6;
            break;
    }
    
    qoe -= 7.0;  // RR has higher overhead than SJF on Windows
    
    if (qoe < 0) qoe = 0;
    if (qoe > 100) qoe = 100;
    return qoe;
}

// ============================================================================
// READY QUEUE EVENT TRACKING
// ============================================================================
void addQueueEvent(PerformanceResult *result, int time, const char *event, const char *queue_state) {
    if (result->event_count < MAX_EVENTS) {
        result->events[result->event_count].time = time;
        strncpy(result->events[result->event_count].event, event, 49);
        result->events[result->event_count].event[49] = '\0';
        strncpy(result->events[result->event_count].queue_state, queue_state, 59);
        result->events[result->event_count].queue_state[59] = '\0';
        result->event_count++;
    }
}

// ============================================================================
// READY QUEUE EVOLUTION TABLE DISPLAY (SINGLE CONSOLIDATED TABLE)
// ============================================================================
void displayReadyQueueEvolutionTable(PerformanceResult *result) {
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("+-----------------------------------------------------------------------+\n");
    printf("|              READY QUEUE EVOLUTION TABLE - ROUND ROBIN               |\n");
    printf("|          Shows complete timeline of arrivals and queue state          |\n");
    printf("+-----------------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-6s %-35s %-30s\n", "Time", "Event", "Ready Queue State");
    setConsoleColor(COLOR_RESET);
    printf("-----------------------------------------------------------------------\n");
    
    for (int i = 0; i < result->event_count; i++) {
        // Color code time column based on event type
        if (strstr(result->events[i].event, "COMPLETED")) {
            setConsoleColor(COLOR_LOW);
        } else if (strstr(result->events[i].event, "PREEMPTED") || strstr(result->events[i].event, "ARRIVED")) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_RESET);
        }
        
        printf("%-6d %-35s ", result->events[i].time, result->events[i].event);
        
        // Color code queue state based on contents
        if (strlen(result->events[i].queue_state) == 0 || strcmp(result->events[i].queue_state, "[]") == 0) {
            setConsoleColor(COLOR_GRAY);  // FIXED: Now properly defined
            printf("%-30s\n", "[EMPTY]");
        } else {
            // Check if queue contains critical processes (P1/P2)
            if (strstr(result->events[i].queue_state, "P1") || strstr(result->events[i].queue_state, "P2")) {
                setConsoleColor(COLOR_CRITICAL);
            } else {
                setConsoleColor(COLOR_HIGH);
            }
            printf("%-30s\n", result->events[i].queue_state);
        }
        setConsoleColor(COLOR_RESET);
    }
    
    printf("-----------------------------------------------------------------------\n\n");
}

// ============================================================================
// ROUND ROBIN SCHEDULING ALGORITHM
// ============================================================================
void simulateRR(Process processes[], PerformanceResult *result) {
    int current_time = 0;
    int gantt_times[500], gantt_pids[500], gantt_count = 0;
    int completed_count = 0;
    int ready_queue[50];  // Circular buffer for ready queue
    int queue_front = 0, queue_rear = 0;
    int queue_size = 0;
    
    // Initialize result structure
    result->event_count = 0;
    strcpy(result->algorithm, "Round Robin (Windows, Quantum=4ms)");
    
    printf("\nRound Robin Execution Sequence (Time Quantum = %d ms):\n", TIME_QUANTUM);
    printf("---------------------------------------------------------------\n");
    
    // Initial population: add processes arriving at time 0
    char queue_snapshot[60] = "";
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (processes[i].arrival_time == 0) {
            ready_queue[queue_rear] = i;
            queue_rear = (queue_rear + 1) % 50;
            queue_size++;
            
            // Build queue snapshot string "P1,P3,P5"
            if (strlen(queue_snapshot) > 0) strcat(queue_snapshot, ",");
            char pid_str[5];
            sprintf(pid_str, "P%d", processes[i].pid);
            strcat(queue_snapshot, pid_str);
            
            char event_msg[50];
            sprintf(event_msg, "P%d ARRIVED", processes[i].pid);
            addQueueEvent(result, current_time, event_msg, queue_snapshot);
        }
    }
    
    if (queue_size == 0) {
        strcpy(queue_snapshot, "[]");
        addQueueEvent(result, current_time, "CPU IDLE", queue_snapshot);
    }
    
    while (completed_count < NUM_PROCESSES) {
        // Add newly arrived processes to ready queue
        for (int i = 0; i < NUM_PROCESSES; i++) {
            if (processes[i].executed < 2 && 
                processes[i].arrival_time <= current_time &&
                processes[i].executed == 0) {
                
                // Check if already in queue
                int in_queue = 0;
                for (int j = 0; j < queue_size; j++) {
                    if (ready_queue[(queue_front + j) % 50] == i) {
                        in_queue = 1;
                        break;
                    }
                }
                if (!in_queue) {
                    ready_queue[queue_rear] = i;
                    queue_rear = (queue_rear + 1) % 50;
                    queue_size++;
                    processes[i].executed = 1; // Mark as started tracking
                    
                    // Build queue snapshot
                    strcpy(queue_snapshot, "");
                    for (int j = 0; j < queue_size; j++) {
                        int idx = ready_queue[(queue_front + j) % 50];
                        if (j > 0) strcat(queue_snapshot, ",");
                        char pid_str[5];
                        sprintf(pid_str, "P%d", processes[idx].pid);
                        strcat(queue_snapshot, pid_str);
                    }
                    
                    char event_msg[50];
                    sprintf(event_msg, "P%d ARRIVED", processes[i].pid);
                    addQueueEvent(result, current_time, event_msg, queue_snapshot);
                }
            }
        }
        
        // Handle idle CPU
        if (queue_size == 0) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < NUM_PROCESSES; i++) {
                if (processes[i].executed < 2 && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            current_time = next_arrival;
            continue;
        }
        
        // Dequeue process
        int current_idx = ready_queue[queue_front];
        queue_front = (queue_front + 1) % 50;
        queue_size--;
        
        Process *p = &processes[current_idx];
        
        // Record start time and response time on first execution
        if (p->first_execution) {
            p->start_time = current_time;
            p->response_time = current_time - p->arrival_time;
            p->first_execution = 0;
        }
        
        // Apply Windows overhead (context switch)
        applyWindowsOverhead(p);
        
        // Calculate time slice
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
                
                int in_queue = 0;
                for (int j = 0; j < queue_size; j++) {
                    if (ready_queue[(queue_front + j) % 50] == i) {
                        in_queue = 1;
                        break;
                    }
                }
                if (!in_queue) {
                    ready_queue[queue_rear] = i;
                    queue_rear = (queue_rear + 1) % 50;
                    queue_size++;
                    processes[i].executed = 1;
                    
                    // Build queue snapshot
                    strcpy(queue_snapshot, "");
                    for (int j = 0; j < queue_size; j++) {
                        int idx = ready_queue[(queue_front + j) % 50];
                        if (j > 0) strcat(queue_snapshot, ",");
                        char pid_str[5];
                        sprintf(pid_str, "P%d", processes[idx].pid);
                        strcat(queue_snapshot, pid_str);
                    }
                    
                    char event_msg[50];
                    sprintf(event_msg, "P%d ARRIVED", processes[i].pid);
                    addQueueEvent(result, processes[i].arrival_time, event_msg, queue_snapshot);
                }
            }
        }
        
        // Check completion
        if (p->remaining_burst == 0) {
            p->completion_time = current_time;
            p->turnaround_time = p->completion_time - p->arrival_time;
            p->waiting_time = p->turnaround_time - p->burst_time;
            p->executed = 2; // Mark completed
            completed_count++;
            
            calculateStreamingMetrics(p, current_time);
            
            // Build queue snapshot (without completed process)
            strcpy(queue_snapshot, "");
            for (int j = 0; j < queue_size; j++) {
                int idx = ready_queue[(queue_front + j) % 50];
                if (j > 0) strcat(queue_snapshot, ",");
                char pid_str[5];
                sprintf(pid_str, "P%d", processes[idx].pid);
                strcat(queue_snapshot, pid_str);
            }
            if (queue_size == 0) strcpy(queue_snapshot, "[]");
            
            char event_msg[50];
            sprintf(event_msg, "P%d COMPLETED (TAT:%dms)", p->pid, p->turnaround_time);
            addQueueEvent(result, current_time, event_msg, queue_snapshot);
        } else {
            // Re-enqueue process
            ready_queue[queue_rear] = current_idx;
            queue_rear = (queue_rear + 1) % 50;
            queue_size++;
            
            // Build queue snapshot (with preempted process at end)
            strcpy(queue_snapshot, "");
            for (int j = 0; j < queue_size; j++) {
                int idx = ready_queue[(queue_front + j) % 50];
                if (j > 0) strcat(queue_snapshot, ",");
                char pid_str[5];
                sprintf(pid_str, "P%d", processes[idx].pid);
                strcat(queue_snapshot, pid_str);
            }
            
            char event_msg[50];
            sprintf(event_msg, "P%d PREEMPTED (Rem:%dms)", p->pid, p->remaining_burst);
            addQueueEvent(result, current_time, event_msg, queue_snapshot);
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
    printf("GANTT CHART - Round Robin Execution Timeline:\n");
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
    printf("|             SCHEDULING RESULTS - ROUND ROBIN                 |\n");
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
}

void displayPerformanceAnalysis(Process processes[], PerformanceResult *result) {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|          TABLE 10 PERFORMANCE ANALYSIS - STREAMLY            |\n");
    printf("|              ROUND ROBIN ON WINDOWS PLATFORM                 |\n");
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
    setConsoleColor(COLOR_TITLE);
    printf("Overall Quality of Experience (QoE): %.1f/100\n", result->overall_qoe);
    setConsoleColor(COLOR_RESET);
    printf("Round Robin Tradeoffs on Windows:\n");
    printf("--------------------------------------------------------------\n");
    printf("✓ Prevents starvation of long jobs (P1 completes earlier than SJF)\n");
    printf("✓ Better response time for interactive tasks (P3, P6)\n");
    printf("✗ Frequent context switches amplify Windows overheads\n");
    printf("✗ Higher jitter for I/O-bound processes (P2) due to preemptions\n");
}











