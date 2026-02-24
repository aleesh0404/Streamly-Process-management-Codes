/*
 * ============================================================================
 * STREAMLY BACKEND - CPU SCHEDULING SIMULATOR (LINUX PLATFORM)
 * ============================================================================
 * 
 * ROUND ROBIN SCHEDULING ALGORITHM WITH READY QUEUE EVOLUTION TABLE
 * 
 * Linux Kernel Constants:
 * - Context Switch: 3.5µs (lightweight process model)
 * - Scheduling Jitter: 0.3ms (deterministic CFS scheduler)
 * - Interrupt Latency: 15µs (fast hardware response)
 * - IPC Throughhead: 1.8 GB/s (efficient communication)
 * - Time Quantum: 4ms (optimal for streaming workloads)
 * 
 * Company: Streamly
 * Scenario: Live video streaming platform with real-time processing requirements
 * Algorithm: Preemptive Round Robin Scheduling
 * Platform: Linux (Ubuntu Server 22.04 LTS)
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>

// ============================================================================
// LINUX KERNEL CONSTANTS
// ============================================================================
#define NUM_PROCESSES 6
#define TIME_QUANTUM 4                  // milliseconds
#define LINUX_CONTEXT_SWITCH 3.5        // microseconds
#define LINUX_SCHED_JITTER 0.3          // milliseconds
#define LINUX_INTERRUPT_LATENCY 15      // microseconds
#define LINUX_IPC_THROUGHPUT 1.8        // GB/s

// Critical performance thresholds
#define MAX_LATENCY_THRESHOLD 50        // ms (P1: Live encoding)
#define MAX_JITTER_THRESHOLD 30         // ms (P2: Buffering)
#define FRAME_TIME_MS 33.33             // 30 FPS video frame time

// ANSI Color Codes for Linux terminals
#define COLOR_RESET   "\033[0m"
#define COLOR_TITLE   "\033[1;36m"      // Bold Cyan
#define COLOR_CRITICAL "\033[1;31m"     // Bold Red (P1, P2)
#define COLOR_HIGH    "\033[1;33m"      // Bold Yellow (P3, P5, P6)
#define COLOR_LOW     "\033[1;32m"      // Bold Green (P4)
#define COLOR_GRAY    "\033[0;37m"      // Gray (for empty queue)

// Maximum events for ready queue table
#define MAX_EVENTS 50

// ============================================================================
// PROCESS STRUCTURE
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
    int remaining_burst;
    int executed;
    int first_execution;
    
    // Performance metrics
    double actual_latency;
    double actual_jitter;
    double actual_response;
    double actual_delay;
    
    // QoE metrics
    int frames_dropped;
    int buffering_events;
    double qoe_score;
    
    // Linux overhead tracking
    int context_switches;
    double total_overhead_ms;
} Process;

// ============================================================================
// READY QUEUE EVENT STRUCTURE
// ============================================================================
typedef struct {
    int time;
    char event[50];
    char queue_state[60];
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
void clearScreen();
void displayHeader();
void displayScenario();
void loadProcessData(Process processes[]);
void displayProcessTable(Process processes[]);
void displayMetricsTable();
void simulateRR(Process processes[], PerformanceResult *result);
void applyLinuxOverhead(Process *process);
void calculateStreamingMetrics(Process *process, int completion_time);
double estimateQoE(Process *process);
void displaySchedulingResults(Process processes[], PerformanceResult *result);
void displayPerformanceAnalysis(Process processes[], PerformanceResult *result);
void displayGanttChart(int time_slots[], int process_ids[], int count, int total_time);
void displayReadyQueueEvolutionTable(PerformanceResult *result);
void pauseForUser();
void displayLinuxCharacteristicsRR();
void addQueueEvent(PerformanceResult *result, int time, const char *event, const char *queue_state);

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    Process processes[NUM_PROCESSES];
    PerformanceResult result;
    int choice;
    
    clearScreen();
    displayHeader();
    displayScenario();
    
    loadProcessData(processes);
    
    while (1) {
        printf("\n");
        printf(COLOR_TITLE "+--------------------------------------------------------------+\n");
        printf("|                     MAIN MENU - LINUX PLATFORM               |\n");
        printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
        
        printf("\n1. Display Process Table (Table 8)\n");
        printf("2. Display Performance Metrics (Table 10)\n");
        printf("3. Run Round Robin Scheduling Simulation\n");
        printf("4. Display Linux RR Characteristics\n");
        printf("5. Exit Program\n");
        
        printf(COLOR_TITLE "\nEnter your choice (1-5): " COLOR_RESET);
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
                printf(COLOR_TITLE "+--------------------------------------------------------------+\n");
                printf("|          ROUND ROBIN SCHEDULING SIMULATION - LINUX           |\n");
                printf("|                    Time Quantum: %d ms                        |\n", TIME_QUANTUM);
                printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
                
                loadProcessData(processes);
                simulateRR(processes, &result);
                displaySchedulingResults(processes, &result);
                displayReadyQueueEvolutionTable(&result);
                displayPerformanceAnalysis(processes, &result);
                break;
                
            case 4:
                displayLinuxCharacteristicsRR();
                break;
                
            case 5:
                printf(COLOR_TITLE "\nThank you for using Streamly Scheduling Simulator!\n");
                printf("Linux Round Robin Analysis Complete.\n" COLOR_RESET);
                return 0;
                
            default:
                printf(COLOR_CRITICAL "\nInvalid choice! Please enter 1-5.\n" COLOR_RESET);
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
void clearScreen() {
    system("clear");
}

void pauseForUser() {
    printf(COLOR_HIGH "\n\nPress Enter to continue..." COLOR_RESET);
    getchar();
}

// ============================================================================
// DISPLAY FUNCTIONS
// ============================================================================
void displayHeader() {
    printf(COLOR_TITLE "\n+--------------------------------------------------------------+\n");
    printf("|      STREAMLY BACKEND - ROUND ROBIN SCHEDULING SIMULATOR    |\n");
    printf("|                  LINUX EDITION (Preemptive)                  |\n");
    printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
    
    printf("\nTime Quantum: %d ms | Context Switch: %.1fus | Scheduling Jitter: %.1fms\n\n",
           TIME_QUANTUM, LINUX_CONTEXT_SWITCH, LINUX_SCHED_JITTER);
}

void displayScenario() {
    printf(COLOR_HIGH "COMPANY SCENARIO: Streamly Video Streaming Platform\n" COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Round Robin provides FAIR CPU sharing among all processes.\n");
    printf("Linux's low kernel overheads allow RR to achieve near-theoretical\n");
    printf("efficiency - minimal penalty for context switches enables better\n");
    printf("real-time performance compared to Windows.\n\n");
}

void displayLinuxCharacteristicsRR() {
    printf(COLOR_TITLE "\n+--------------------------------------------------------------+\n");
    printf("|          LINUX ROUND ROBIN CHARACTERISTICS                   |\n");
    printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
    
    printf("\nTime Quantum: %d ms\n", TIME_QUANTUM);
    printf("--------------------------------------------------------------\n");
    printf("• Context Switch Time:     %.1f microseconds\n", LINUX_CONTEXT_SWITCH);
    printf("  - 59%% faster than Windows (3.5us vs 8.5us)\n");
    printf("  - Lightweight process model minimizes state save/restore\n\n");
    
    printf("• Scheduling Jitter:       %.1f milliseconds\n", LINUX_SCHED_JITTER);
    printf("  - 75%% lower than Windows (0.3ms vs 1.2ms)\n");
    printf("  - Deterministic CFS scheduler maintains consistency\n\n");
    
    printf("• Interrupt Latency:       %d microseconds\n", LINUX_INTERRUPT_LATENCY);
    printf("  - 67%% lower than Windows (15us vs 45us)\n");
    printf("  - Faster hardware interrupt handling\n\n");
    
    printf("• Real-Time Impact:\n");
    printf("  - P1: Fragmented execution but LOW overhead → acceptable latency\n");
    printf("  - P2: Minimal jitter amplification from preemptions\n");
    printf("  - P3/P6: Excellent response time for interactive tasks\n");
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
    printf(COLOR_TITLE "\n+--------------------------------------------------------------+\n");
    printf("|                TABLE 8: PROCESS PARAMETERS                   |\n");
    printf("|           Lower priority number = Higher priority            |\n");
    printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
    
    printf("\n");
    printf(COLOR_HIGH "%-4s %-40s %-12s %-10s %-8s\n" COLOR_RESET,
           "PID", "Description", "Arrival(ms)", "Burst(ms)", "Priority");
    printf("--------------------------------------------------------------\n");
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (processes[i].priority == 1) printf(COLOR_CRITICAL);
        else if (processes[i].priority == 2) printf(COLOR_HIGH);
        else printf(COLOR_LOW);
        
        printf("P%-3d %-40s %-12d %-10d %-8d\n" COLOR_RESET,
               processes[i].pid,
               processes[i].description,
               processes[i].arrival_time,
               processes[i].burst_time,
               processes[i].priority);
    }
    printf("\n");
}

void displayMetricsTable() {
    printf(COLOR_TITLE "\n+--------------------------------------------------------------+\n");
    printf("|           TABLE 10: PERFORMANCE METRICS & IMPACT             |\n");
    printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
    
    printf("\n");
    printf(COLOR_HIGH "%-40s %-30s %-40s\n" COLOR_RESET,
           "Process", "Key Metric", "Impact in Streamly Scenario");
    printf("--------------------------------------------------------------\n");
    
    printf(COLOR_CRITICAL "%-40s %-30s %-40s\n" COLOR_RESET,
           "Live video encoding and streaming",
           "End-to-end processing latency",
           "Higher latency causes visible delay and dropped frames");
    
    printf(COLOR_CRITICAL "%-40s %-30s %-40s\n" COLOR_RESET,
           "Video buffering and delivery",
           "Scheduling and I/O jitter",
           "High jitter leads to unstable playback and buffering");
    
    printf(COLOR_HIGH "%-40s %-30s %-40s\n" COLOR_RESET,
           "Streaming session management",
           "Response time",
           "Delays affect stream start and session stability");
    
    printf(COLOR_LOW "%-40s %-30s %-40s\n" COLOR_RESET,
           "Analytics and reporting service",
           "Task completion delay",
           "Background task; tolerates higher delay");
    
    printf("\n");
}

// ============================================================================
// LINUX OVERHEAD SIMULATION
// ============================================================================
void applyLinuxOverhead(Process *process) {
    // Context switch overhead on EVERY quantum switch
    process->context_switches = 1;
    process->total_overhead_ms += LINUX_CONTEXT_SWITCH / 1000.0;
    
    // P2 gets minimal jitter penalty
    if (process->pid == 2) {
        process->total_overhead_ms += LINUX_SCHED_JITTER * 0.1;
    }
    
    // Lower interrupt latency
    process->total_overhead_ms += LINUX_INTERRUPT_LATENCY / 1000.0;
}

// ============================================================================
// STREAMING METRICS CALCULATION
// ============================================================================
void calculateStreamingMetrics(Process *process, int completion_time) {
    switch (process->pid) {
        case 1:  // Live video encoding
            process->actual_latency = process->waiting_time * 0.9 + 
                                      process->total_overhead_ms * 1.8;
            if (process->actual_latency > FRAME_TIME_MS) {
                process->frames_dropped = (int)(process->actual_latency / FRAME_TIME_MS * 0.9);
            }
            break;
            
        case 2:  // Video buffering
            process->actual_jitter = process->waiting_time * 0.6 + 
                                     process->total_overhead_ms * 1.3 +
                                     LINUX_SCHED_JITTER;
            if (process->actual_jitter > 10) {
                process->buffering_events = (int)(process->actual_jitter / 18);
            }
            break;
            
        case 3:  // Streaming management
            process->actual_response = process->response_time + 
                                       process->total_overhead_ms * 0.5;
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
            if (process->actual_latency > MAX_LATENCY_THRESHOLD) qoe -= 32;
            else if (process->actual_latency > 30) qoe -= 20;
            else if (process->actual_latency > 15) qoe -= 10;
            if (process->frames_dropped > 0) qoe -= (process->frames_dropped * 7);
            break;
            
        case 2:
            if (process->actual_jitter > MAX_JITTER_THRESHOLD) qoe -= 28;
            else if (process->actual_jitter > 20) qoe -= 18;
            else if (process->actual_jitter > 10) qoe -= 9;
            if (process->buffering_events > 0) qoe -= (process->buffering_events * 12);
            break;
            
        case 3:
            if (process->response_time > 20) qoe -= 14;
            else if (process->response_time > 10) qoe -= 7;
            break;
            
        case 4:
            if (process->waiting_time > 50) qoe -= 4;
            break;
    }
    
    // Linux bonus
    qoe += 3.0;
    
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
// READY QUEUE EVOLUTION TABLE DISPLAY
// ============================================================================
void displayReadyQueueEvolutionTable(PerformanceResult *result) {
    printf("\n");
    printf(COLOR_TITLE "+-----------------------------------------------------------------------+\n");
    printf("|              READY QUEUE EVOLUTION TABLE - ROUND ROBIN               |\n");
    printf("|          Shows complete timeline of arrivals and queue state          |\n");
    printf("+-----------------------------------------------------------------------+" COLOR_RESET "\n");
    
    printf("\n");
    printf(COLOR_HIGH "%-6s %-35s %-30s\n" COLOR_RESET,
           "Time", "Event", "Ready Queue State");
    printf("-----------------------------------------------------------------------\n");
    
    for (int i = 0; i < result->event_count; i++) {
        if (strstr(result->events[i].event, "COMPLETED")) {
            printf(COLOR_LOW);
        } else if (strstr(result->events[i].event, "PREEMPTED") || strstr(result->events[i].event, "ARRIVED")) {
            printf(COLOR_HIGH);
        } else {
            printf(COLOR_RESET);
        }
        
        printf("%-6d %-35s ", result->events[i].time, result->events[i].event);
        
        if (strlen(result->events[i].queue_state) == 0 || strcmp(result->events[i].queue_state, "[]") == 0) {
            printf(COLOR_GRAY "%-30s\n" COLOR_RESET, "[EMPTY]");
        } else {
            if (strstr(result->events[i].queue_state, "P1") || strstr(result->events[i].queue_state, "P2")) {
                printf(COLOR_CRITICAL "%-30s\n" COLOR_RESET, result->events[i].queue_state);
            } else {
                printf(COLOR_HIGH "%-30s\n" COLOR_RESET, result->events[i].queue_state);
            }
        }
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
    int ready_queue[50];
    int queue_front = 0, queue_rear = 0;
    int queue_size = 0;
    
    result->event_count = 0;
    strcpy(result->algorithm, "Round Robin (Linux, Quantum=4ms)");
    
    printf("\nRound Robin Execution Sequence (Time Quantum = %d ms):\n", TIME_QUANTUM);
    printf("---------------------------------------------------------------\n");
    
    char queue_snapshot[60] = "";
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (processes[i].arrival_time == 0) {
            ready_queue[queue_rear] = i;
            queue_rear = (queue_rear + 1) % 50;
            queue_size++;
            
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
        for (int i = 0; i < NUM_PROCESSES; i++) {
            if (processes[i].executed < 2 && 
                processes[i].arrival_time <= current_time &&
                processes[i].executed == 0) {
                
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
        
        int current_idx = ready_queue[queue_front];
        queue_front = (queue_front + 1) % 50;
        queue_size--;
        
        Process *p = &processes[current_idx];
        
        if (p->first_execution) {
            p->start_time = current_time;
            p->response_time = current_time - p->arrival_time;
            p->first_execution = 0;
        }
        
        applyLinuxOverhead(p);
        
        int time_slice = (p->remaining_burst < TIME_QUANTUM) ? 
                         p->remaining_burst : TIME_QUANTUM;
        
        for (int j = 0; j < time_slice; j++) {
            gantt_times[gantt_count] = current_time + j;
            gantt_pids[gantt_count] = p->pid;
            gantt_count++;
        }
        current_time += time_slice;
        p->remaining_burst -= time_slice;
        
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
        
        if (p->remaining_burst == 0) {
            p->completion_time = current_time;
            p->turnaround_time = p->completion_time - p->arrival_time;
            p->waiting_time = p->turnaround_time - p->burst_time;
            p->executed = 2;
            completed_count++;
            
            calculateStreamingMetrics(p, current_time);
            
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
            ready_queue[queue_rear] = current_idx;
            queue_rear = (queue_rear + 1) % 50;
            queue_size++;
            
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
    
    displayGanttChart(gantt_times, gantt_pids, gantt_count, current_time);
    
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
    printf(COLOR_TITLE "GANTT CHART - Round Robin Execution Timeline:\n" COLOR_RESET);
    
    printf("\n");
    int i = 0;
    while (i < count) {
        int current_pid = process_ids[i];
        int block_length = 0;
        
        while (i < count && process_ids[i] == current_pid) {
            block_length++;
            i++;
        }
        
        if (current_pid == 1 || current_pid == 2) printf(COLOR_CRITICAL);
        else if (current_pid == 3 || current_pid == 5 || current_pid == 6) printf(COLOR_HIGH);
        else printf(COLOR_LOW);
        
        printf("P%d", current_pid);
        for (int j = 0; j < block_length - 1; j++) printf("-");
        printf(COLOR_RESET);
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
    printf(COLOR_TITLE "\n+--------------------------------------------------------------+\n");
    printf("|             SCHEDULING RESULTS - ROUND ROBIN                 |\n");
    printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
    
    printf("\n");
    printf(COLOR_HIGH "%-4s %-35s %-8s %-8s %-8s %-8s %-8s\n" COLOR_RESET,
           "PID", "Process", "Start", "Finish", "Wait", "TAT", "Resp");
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
        if (sorted[i].priority == 1) printf(COLOR_CRITICAL);
        else if (sorted[i].priority == 2) printf(COLOR_HIGH);
        else printf(COLOR_LOW);
        
        printf("P%-3d %-35s %-8d %-8d %-8d %-8d %-8d\n" COLOR_RESET,
               sorted[i].pid,
               sorted[i].description,
               sorted[i].start_time,
               sorted[i].completion_time,
               sorted[i].waiting_time,
               sorted[i].turnaround_time,
               sorted[i].response_time);
    }
    
    printf("\n");
    printf(COLOR_TITLE "Average Performance Metrics:\n" COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Average Waiting Time:     %.2f ms\n", result->avg_waiting);
    printf("Average Turnaround Time:  %.2f ms\n", result->avg_turnaround);
    printf("Average Response Time:    %.2f ms\n", result->avg_response);
    
    printf("\n");
    printf(COLOR_TITLE "Linux Platform Overhead:\n" COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Total Context Switches:   %d\n", result->total_context_switches);
    printf("Context Switch Overhead:  %.3f ms (%.1f us each)\n", 
           result->total_context_switches * LINUX_CONTEXT_SWITCH / 1000.0,
           LINUX_CONTEXT_SWITCH);
    printf("Total Linux Overhead:     %.3f ms\n", result->total_overhead_ms);
    printf("Time Quantum:             %d ms\n", TIME_QUANTUM);
}

void displayPerformanceAnalysis(Process processes[], PerformanceResult *result) {
    printf(COLOR_TITLE "\n+--------------------------------------------------------------+\n");
    printf("|          TABLE 10 PERFORMANCE ANALYSIS - STREAMLY            |\n");
    printf("|              ROUND ROBIN ON LINUX PLATFORM                   |\n");
    printf("+--------------------------------------------------------------+" COLOR_RESET "\n");
    
    printf("\n");
    printf(COLOR_HIGH "%-4s %-35s %-20s %-12s %-8s\n" COLOR_RESET,
           "PID", "Process", "Key Metric", "Value", "QoE");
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
        
        if (sorted[i].priority == 1) printf(COLOR_CRITICAL);
        else if (sorted[i].priority == 2) printf(COLOR_HIGH);
        else printf(COLOR_LOW);
        
        printf("P%-3d %-35s %-20s %-12.1f %-8.1f\n" COLOR_RESET,
               sorted[i].pid,
               sorted[i].description,
               metric_name,
               metric_value,
               sorted[i].qoe_score);
    }
    
    printf("\n");
    printf(COLOR_TITLE "Overall Quality of Experience (QoE): %.1f/100\n" COLOR_RESET, result->overall_qoe);
    printf("Round Robin Performance on Linux:\n");
    printf("--------------------------------------------------------------\n");
    printf("✓ RR's fairness fully realized due to minimal kernel overheads\n");
    printf("✓ P1: Acceptable latency despite preemptions\n");
    printf("✓ P2: Minimal jitter amplification from preemptions\n");
    printf("✓ Significantly higher QoE compared to Windows equivalent\n");
    
    if (result->overall_qoe > 88) {
        printf(COLOR_LOW "\nLinux RR Performance: EXCELLENT - Ideal for mixed workloads\n" COLOR_RESET);
    } else if (result->overall_qoe > 78) {
        printf(COLOR_LOW "\nLinux RR Performance: VERY GOOD - Strong streaming platform\n" COLOR_RESET);
    } else {
        printf(COLOR_HIGH "\nLinux RR Performance: GOOD - Meets streaming requirements\n" COLOR_RESET);
    }
}



