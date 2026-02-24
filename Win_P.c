/*
 * ============================================================================
 * STREAMLY BACKEND - CPU SCHEDULING SIMULATOR (WINDOWS PLATFORM)
 * ============================================================================
 * 
 * SEMI-PRACTICAL MODEL EXPLANATION:
 * This simulation implements the Priority Scheduling algorithm for Streamly's
 * video streaming backend. Unlike SJF which selects by burst time, Priority
 * Scheduling selects processes based on explicit priority values (lower number
 * = higher priority), with Windows-specific kernel overheads creating real-world
 * performance characteristics that differ from Linux:
 * 
 * Windows Kernel Constants:
 * - Context Switch: 8.5µs (higher due to thread-based architecture)
 * - Scheduling Jitter: 1.2ms (additional variability)
 * - Interrupt Latency: 45µs 
 * - IPC Overhead: 0.9 GB/s throughput
 * 
 * These constants simulate actual performance characteristics Streamly would
 * experience on Windows servers, where priority enforcement interacts with
 * kernel overheads to impact real-time video processing tasks (P1, P2).
 * 
 * Company: Streamly
 * Scenario: Live video streaming platform with real-time processing requirements
 * Algorithm: Non-Preemptive Priority Scheduling
 * Platform: Windows Server 2022
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <limits.h>  // For INT_MAX

// ============================================================================
// WINDOWS KERNEL CONSTANTS (Real-world simulation values)
// ============================================================================
#define NUM_PROCESSES 6
#define WINDOWS_CONTEXT_SWITCH 8.5      // microseconds
#define WINDOWS_SCHED_JITTER 1.2        // milliseconds
#define WINDOWS_INTERRUPT_LATENCY 45    // microseconds
#define WINDOWS_IPC_THROUGHPUT 0.9      // GB/s

// Critical performance thresholds for streaming
#define MAX_LATENCY_THRESHOLD 50        // ms (P1: Live encoding)
#define MAX_JITTER_THRESHOLD 30         // ms (P2: Buffering)
#define FRAME_TIME_MS 33.33             // 30 FPS video frame time

// Console colors for Windows
#define COLOR_RESET 7
#define COLOR_TITLE 11      // Cyan
#define COLOR_CRITICAL 12   // Red (P1, P2)
#define COLOR_HIGH 14       // Yellow (P3, P5, P6)
#define COLOR_LOW 10        // Green (P4)

// ============================================================================
// PROCESS STRUCTURE (Based on Table 8)
// ============================================================================
typedef struct {
    int pid;                // Process ID
    char description[60];   // Process description
    char key_metric[40];    // Key performance metric from Table 10
    char impact[100];       // Impact description from Table 10
    int arrival_time;       // Arrival time (ms)
    int burst_time;         // CPU burst time (ms)
    int priority;           // Priority (1 = highest, 3 = lowest)
    
    // Scheduling results
    int start_time;
    int completion_time;
    int turnaround_time;
    int waiting_time;
    int response_time;
    
    // Performance metrics (Table 10)
    double actual_latency;      // For P1: End-to-end latency
    double actual_jitter;       // For P2: Scheduling jitter
    double actual_response;     // For P3: Response time
    double actual_delay;        // For P4: Task completion delay
    
    // Quality of Experience metrics
    int frames_dropped;         // Estimated frames dropped (P1)
    int buffering_events;       // Estimated buffering events (P2)
    double qoe_score;           // Quality of Experience (0-100)
    
    // Windows overhead tracking
    int context_switches;
    double total_overhead_ms;
    int executed;               // Flag to track if process has been executed
} Process;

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
    
    // Critical process performance
    double p1_encoding_latency;
    double p2_buffering_jitter;
    int total_frames_dropped;
    int total_buffering_events;
    double overall_qoe;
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
void simulatePriority(Process processes[], PerformanceResult *result);
void applyWindowsOverhead(Process *process, int is_first_process);
void calculateStreamingMetrics(Process *process, int completion_time);
double estimateQoE(Process *process);
void displaySchedulingResults(Process processes[], PerformanceResult *result);
void displayPerformanceAnalysis(Process processes[], PerformanceResult *result);
void displayGanttChart(int time_slots[], int process_ids[], int count, int total_time);
void pauseForUser();
void displayWindowsCharacteristicsPriority();
int findHighestPriorityJob(Process processes[], int current_time);

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    // Set console to UTF-8 to properly display special characters
    SetConsoleOutputCP(65001);
    
    Process processes[NUM_PROCESSES];
    PerformanceResult result;
    int choice;
    
    // Set console title
    SetConsoleTitle("Streamly Backend - Priority Scheduling (Windows)");
    
    clearScreen();
    displayHeader();
    displayScenario();
    
    loadProcessData(processes);
    
    // Main program loop
    while (1) {
        printf("\n");
        setConsoleColor(COLOR_TITLE);
        printf("+--------------------------------------------------------------+\n");
        printf("|                     MAIN MENU - WINDOWS PLATFORM             |\n");
        printf("+--------------------------------------------------------------+\n");
        setConsoleColor(COLOR_RESET);
        
        printf("\n1. Display Process Table (Table 8)\n");
        printf("2. Display Performance Metrics (Table 10)\n");
        printf("3. Run Priority Scheduling Simulation\n");
        printf("4. Display Windows Priority Scheduling Characteristics\n");
        printf("5. Exit Program\n");
        
        setConsoleColor(COLOR_TITLE);
        printf("\nEnter your choice (1-5): ");
        setConsoleColor(COLOR_RESET);
        scanf("%d", &choice);
        while (getchar() != '\n'); // Clear input buffer
        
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
                printf("|          PRIORITY SCHEDULING SIMULATION - WINDOWS            |\n");
                printf("+--------------------------------------------------------------+\n");
                setConsoleColor(COLOR_RESET);
                
                // Reset process states
                loadProcessData(processes);
                simulatePriority(processes, &result);
                displaySchedulingResults(processes, &result);
                displayPerformanceAnalysis(processes, &result);
                break;
                
            case 4:
                displayWindowsCharacteristicsPriority();
                break;
                
            case 5:
                setConsoleColor(COLOR_TITLE);
                printf("\nThank you for using Streamly Scheduling Simulator!\n");
                printf("Windows Platform Analysis Complete.\n");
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
    printf("|            STREAMLY BACKEND - CPU SCHEDULING SIMULATOR       |\n");
    printf("|              WINDOWS PRIORITY EDITION (Non-Preemptive)       |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nSEMI-PRACTICAL MODEL: Priority algorithm with Windows-specific overheads\n");
    printf("Context Switch: %.1fus | Scheduling Jitter: %.1fms | IPC Throughput: %.1f GB/s\n\n",
           WINDOWS_CONTEXT_SWITCH, WINDOWS_SCHED_JITTER, WINDOWS_IPC_THROUGHPUT);
}

void displayScenario() {
    setConsoleColor(COLOR_HIGH);
    printf("COMPANY SCENARIO: Streamly Video Streaming Platform\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("Priority Scheduling enforces explicit priority hierarchy:\n");
    printf("• Priority 1 (Highest): P1 (encoding), P2 (buffering) - CRITICAL\n");
    printf("• Priority 2 (Medium):  P3 (session mgmt), P5 (validation), P6 (auth)\n");
    printf("• Priority 3 (Lowest):  P4 (analytics) - Background task\n\n");
    
    setConsoleColor(COLOR_CRITICAL);
    printf("PRIORITY NOTE: Critical processes (P1/P2) ALWAYS run before lower\n");
    printf("priority tasks, but Windows overheads still impact real-time performance.\n");
    setConsoleColor(COLOR_RESET);
}

void displayWindowsCharacteristicsPriority() {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|        WINDOWS PRIORITY SCHEDULING CHARACTERISTICS           |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nWindows Server 2022 Priority Handling:\n");
    printf("--------------------------------------------------------------\n");
    printf("• Priority Enforcement: Strict hierarchy (P1/P2 always before P3-P6)\n");
    printf("  - Eliminates starvation risk for critical processes\n");
    printf("  - BUT lower-priority processes (P4) may experience long waits\n\n");
    
    printf("• Context Switch Impact:\n");
    printf("  - 8.5µs overhead per switch still applies\n");
    printf("  - Fewer switches than SJF/RR (priority groups reduce decisions)\n");
    printf("  - However, P2 still suffers 1.2ms jitter penalty per execution\n\n");
    
    printf("• Real-Time Implications:\n");
    printf("  - P1/P2: Guaranteed execution order but Windows overheads still cause\n");
    printf("           latency/jitter (less severe than SJF starvation)\n");
    printf("  - P4: May wait significantly behind priority 1/2 processes\n");
    printf("  - Overall: Better predictability than SJF for critical tasks\n");
}

// ============================================================================
// PROCESS DATA MANAGEMENT (Same as SJF)
// ============================================================================
void loadProcessData(Process processes[]) {
    // P1: Live video encoding service (Priority 1 - Highest)
    processes[0].pid = 1;
    strcpy(processes[0].description, "Live video encoding service");
    strcpy(processes[0].key_metric, "End-to-end processing latency");
    strcpy(processes[0].impact, "Higher latency causes visible delay and dropped frames");
    processes[0].arrival_time = 0;
    processes[0].burst_time = 12;
    processes[0].priority = 1;
    processes[0].executed = 0;
    
    // P2: Video buffering and stream delivery (Priority 1 - Highest)
    processes[1].pid = 2;
    strcpy(processes[1].description, "Video buffering and stream delivery");
    strcpy(processes[1].key_metric, "Scheduling and I/O jitter");
    strcpy(processes[1].impact, "High jitter leads to unstable playback and buffering");
    processes[1].arrival_time = 1;
    processes[1].burst_time = 8;
    processes[1].priority = 1;
    processes[1].executed = 0;
    
    // P3: Streaming session management service (Priority 2 - Medium)
    processes[2].pid = 3;
    strcpy(processes[2].description, "Streaming session management service");
    strcpy(processes[2].key_metric, "Response time");
    strcpy(processes[2].impact, "Delays affect stream start and session stability");
    processes[2].arrival_time = 2;
    processes[2].burst_time = 5;
    processes[2].priority = 2;
    processes[2].executed = 0;
    
    // P4: Analytics and reporting service (Priority 3 - Lowest)
    processes[3].pid = 4;
    strcpy(processes[3].description, "Analytics and reporting service");
    strcpy(processes[3].key_metric, "Task completion delay");
    strcpy(processes[3].impact, "Background task; tolerates higher delay");
    processes[3].arrival_time = 3;
    processes[3].burst_time = 6;
    processes[3].priority = 3;
    processes[3].executed = 0;
    
    // P5: Content ingestion & format validation (Priority 2 - Medium)
    processes[4].pid = 5;
    strcpy(processes[4].description, "Content ingestion & format validation");
    strcpy(processes[4].key_metric, "Validation throughput");
    strcpy(processes[4].impact, "Delays content availability");
    processes[4].arrival_time = 4;
    processes[4].burst_time = 7;
    processes[4].priority = 2;
    processes[4].executed = 0;
    
    // P6: User authentication & access control (Priority 2 - Medium)
    processes[5].pid = 6;
    strcpy(processes[5].description, "User authentication & access control");
    strcpy(processes[5].key_metric, "Auth response time");
    strcpy(processes[5].impact, "Delays user login and access");
    processes[5].arrival_time = 5;
    processes[5].burst_time = 4;
    processes[5].priority = 2;
    processes[5].executed = 0;
    
    // Initialize scheduling and performance fields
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
        // Color code by priority
        if (processes[i].priority == 1) {
            setConsoleColor(COLOR_CRITICAL);  // Red for critical
        } else if (processes[i].priority == 2) {
            setConsoleColor(COLOR_HIGH);      // Yellow for high
        } else {
            setConsoleColor(COLOR_LOW);       // Green for low
        }
        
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
    
    // Row 1: Live video encoding
    setConsoleColor(COLOR_CRITICAL);
    printf("%-40s %-30s %-40s\n",
           "Live video encoding and streaming",
           "End-to-end processing latency",
           "Higher latency causes visible delay and dropped frames");
    
    // Row 2: Video buffering
    setConsoleColor(COLOR_CRITICAL);
    printf("%-40s %-30s %-40s\n",
           "Video buffering and delivery",
           "Scheduling and I/O jitter",
           "High jitter leads to unstable playback and buffering");
    
    // Row 3: Streaming management
    setConsoleColor(COLOR_HIGH);
    printf("%-40s %-30s %-40s\n",
           "Streaming session management",
           "Response time",
           "Delays affect stream start and session stability");
    
    // Row 4: Analytics service
    setConsoleColor(COLOR_LOW);
    printf("%-40s %-30s %-40s\n",
           "Analytics and reporting service",
           "Task completion delay",
           "Background task; tolerates higher delay");
    
    setConsoleColor(COLOR_RESET);
    printf("\n");
}

// ============================================================================
// WINDOWS OVERHEAD SIMULATION (Same as SJF)
// ============================================================================
void applyWindowsOverhead(Process *process, int is_first_process) {
    if (!is_first_process) {
        // Every process switch incurs context switch overhead
        process->context_switches = 1;
        process->total_overhead_ms += WINDOWS_CONTEXT_SWITCH / 1000.0;  // Convert µs to ms
    }
    
    // P2 (Buffering) is particularly affected by scheduling jitter
    if (process->pid == 2) {
        process->total_overhead_ms += WINDOWS_SCHED_JITTER;
    }
    
    // All processes have some interrupt latency overhead
    process->total_overhead_ms += WINDOWS_INTERRUPT_LATENCY / 1000.0;
}

// ============================================================================
// STREAMING METRICS CALCULATION (Same as SJF)
// ============================================================================
void calculateStreamingMetrics(Process *process, int completion_time) {
    // Calculate Table 10 metrics based on process type
    switch (process->pid) {
        case 1:  // Live video encoding
            process->actual_latency = process->waiting_time * 0.8 + 
                                      process->total_overhead_ms * 2.0;
            
            // Estimate dropped frames based on latency
            if (process->actual_latency > FRAME_TIME_MS) {
                process->frames_dropped = (int)(process->actual_latency / FRAME_TIME_MS);
            }
            break;
            
        case 2:  // Video buffering
            process->actual_jitter = process->waiting_time * 0.6 + 
                                     process->total_overhead_ms * 1.5 +
                                     WINDOWS_SCHED_JITTER;
            
            // Estimate buffering events based on jitter
            if (process->actual_jitter > 10) {
                process->buffering_events = (int)(process->actual_jitter / 15);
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
    
    // Calculate Quality of Experience
    process->qoe_score = estimateQoE(process);
}

double estimateQoE(Process *process) {
    double qoe = 100.0;
    
    switch (process->pid) {
        case 1:  // Encoding - very sensitive
            if (process->actual_latency > MAX_LATENCY_THRESHOLD) qoe -= 50;
            else if (process->actual_latency > 30) qoe -= 30;
            else if (process->actual_latency > 15) qoe -= 15;
            
            if (process->frames_dropped > 0) qoe -= (process->frames_dropped * 8);
            break;
            
        case 2:  // Buffering - sensitive
            if (process->actual_jitter > MAX_JITTER_THRESHOLD) qoe -= 40;
            else if (process->actual_jitter > 20) qoe -= 25;
            else if (process->actual_jitter > 10) qoe -= 10;
            
            if (process->buffering_events > 0) qoe -= (process->buffering_events * 15);
            break;
            
        case 3:  // Management - moderately sensitive
            if (process->response_time > 20) qoe -= 20;
            else if (process->response_time > 10) qoe -= 10;
            break;
            
        case 4:  // Analytics - not sensitive
            if (process->waiting_time > 50) qoe -= 5;
            break;
    }
    
    // Apply Windows penalty
    qoe -= 5.0;  // Windows typically has 5-10% lower QoE than Linux
    
    if (qoe < 0) qoe = 0;
    if (qoe > 100) qoe = 100;
    
    return qoe;
}

// ============================================================================
// PRIORITY SCHEDULING ALGORITHM (Non-Preemptive)
// ============================================================================
int findHighestPriorityJob(Process processes[], int current_time) {
    int highest_priority_index = -1;
    int highest_priority = INT_MAX;  // Lower number = higher priority
    
    // Find process with highest priority (lowest priority number) among arrived & unexecuted processes
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (!processes[i].executed && 
            processes[i].arrival_time <= current_time) {
            
            // Higher priority found (lower number)
            if (processes[i].priority < highest_priority) {
                highest_priority = processes[i].priority;
                highest_priority_index = i;
            }
            // Same priority - break tie by arrival time (FCFS within priority level)
            else if (processes[i].priority == highest_priority) {
                if (highest_priority_index == -1 || 
                    processes[i].arrival_time < processes[highest_priority_index].arrival_time) {
                    highest_priority_index = i;
                }
            }
        }
    }
    
    return highest_priority_index;
}

void simulatePriority(Process processes[], PerformanceResult *result) {
    int current_time = 0;
    int gantt_times[200], gantt_pids[200], gantt_count = 0;
    int executed_count = 0;
    int is_first_process = 1;
    
    printf("\nPriority Scheduling Execution Sequence (Non-Preemptive):\n");
    printf("---------------------------------------------------------------\n\n");
    
    // Execute until all processes are completed
    while (executed_count < NUM_PROCESSES) {
        // Find highest priority job among arrived processes
        int next_index = findHighestPriorityJob(processes, current_time);
        
        // If no process has arrived yet, advance time to next arrival
        if (next_index == -1) {
            int min_arrival = INT_MAX;
            for (int i = 0; i < NUM_PROCESSES; i++) {
                if (!processes[i].executed && processes[i].arrival_time < min_arrival) {
                    min_arrival = processes[i].arrival_time;
                }
            }
            current_time = min_arrival;
            continue;
        }
        
        // Record start time and response time
        processes[next_index].start_time = current_time;
        processes[next_index].response_time = current_time - processes[next_index].arrival_time;
        
        // Apply Windows-specific overhead (except for first process)
        applyWindowsOverhead(&processes[next_index], is_first_process);
        is_first_process = 0;
        
        printf("Time %3d ms: ", current_time);
        setConsoleColor(COLOR_CRITICAL);
        printf("START ");
        setConsoleColor(COLOR_RESET);
        printf("P%d (%s) | Priority:%d | Burst:%dms\n", 
               processes[next_index].pid, 
               processes[next_index].description,
               processes[next_index].priority,
               processes[next_index].burst_time);
        
        // Add to Gantt chart
        for (int j = 0; j < processes[next_index].burst_time; j++) {
            gantt_times[gantt_count] = current_time + j;
            gantt_pids[gantt_count] = processes[next_index].pid;
            gantt_count++;
        }
        
        // Execute the process (non-preemptive)
        current_time += processes[next_index].burst_time;
        
        // Record completion and calculate times
        processes[next_index].completion_time = current_time;
        processes[next_index].turnaround_time = processes[next_index].completion_time - processes[next_index].arrival_time;
        processes[next_index].waiting_time = processes[next_index].turnaround_time - processes[next_index].burst_time;
        
        // Calculate streaming-specific metrics
        calculateStreamingMetrics(&processes[next_index], current_time);
        
        printf("Time %3d ms: ", current_time);
        setConsoleColor(COLOR_LOW);
        printf("COMPLETE ");
        setConsoleColor(COLOR_RESET);
        printf("P%d | Wait:%dms | Response:%dms | QoE:%.1f\n\n", 
               processes[next_index].pid, 
               processes[next_index].waiting_time,
               processes[next_index].response_time,
               processes[next_index].qoe_score);
        
        // Mark as executed
        processes[next_index].executed = 1;
        executed_count++;
    }
    
    // Display Gantt chart
    displayGanttChart(gantt_times, gantt_pids, gantt_count, current_time);
    
    // Calculate performance results
    strcpy(result->algorithm, "Priority (Windows, Non-Preemptive)");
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
// RESULTS DISPLAY (Same as SJF with minor text updates)
// ============================================================================
void displayGanttChart(int time_slots[], int process_ids[], int count, int total_time) {
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("GANTT CHART - Priority Execution Timeline:\n");
    setConsoleColor(COLOR_RESET);
    
    // Print process blocks
    printf("\n");
    int i = 0;
    while (i < count) {
        int current_pid = process_ids[i];
        int block_length = 0;
        
        while (i < count && process_ids[i] == current_pid) {
            block_length++;
            i++;
        }
        
        // Color code based on process priority
        if (current_pid == 1 || current_pid == 2) {
            setConsoleColor(COLOR_CRITICAL);
        } else if (current_pid == 3 || current_pid == 5 || current_pid == 6) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_LOW);
        }
        
        printf("P%d", current_pid);
        for (int j = 0; j < block_length - 1; j++) printf("-");
        setConsoleColor(COLOR_RESET);
    }
    printf("\n");
    
    // Print timeline markers
    printf("0");
    for (int i = 1; i <= total_time; i++) {
        if (i % 5 == 0) {
            if (i < 10)
                printf("    %d", i);
            else if (i < 100)
                printf("   %d", i);
            else
                printf("  %d", i);
        }
    }
    printf("\n\n");
}

void displaySchedulingResults(Process processes[], PerformanceResult *result) {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|              SCHEDULING RESULTS - PRIORITY                   |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-35s %-8s %-8s %-8s %-8s %-8s\n",
           "PID", "Process", "Start", "Finish", "Wait", "TAT", "Resp");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    // Sort processes by PID for display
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
        // Color code by priority
        if (sorted[i].priority == 1) {
            setConsoleColor(COLOR_CRITICAL);
        } else if (sorted[i].priority == 2) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_LOW);
        }
        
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
    printf("Priority Enforcement:     Strict hierarchy prevents P1/P2 starvation\n");
}

void displayPerformanceAnalysis(Process processes[], PerformanceResult *result) {
    setConsoleColor(COLOR_TITLE);
    printf("\n+--------------------------------------------------------------+\n");
    printf("|          TABLE 10 PERFORMANCE ANALYSIS - STREAMLY            |\n");
    printf("|            PRIORITY ALGORITHM ON WINDOWS PLATFORM            |\n");
    printf("+--------------------------------------------------------------+\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-35s %-20s %-12s %-8s\n",
           "PID", "Process", "Key Metric", "Value", "QoE");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    // Sort processes by PID for display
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
            case 1:
                strcpy(metric_name, "Latency (ms)");
                metric_value = sorted[i].actual_latency;
                break;
            case 2:
                strcpy(metric_name, "Jitter (ms)");
                metric_value = sorted[i].actual_jitter;
                break;
            case 3:
                strcpy(metric_name, "Response (ms)");
                metric_value = sorted[i].actual_response;
                break;
            case 4:
                strcpy(metric_name, "Delay (ms)");
                metric_value = sorted[i].actual_delay;
                break;
            default:
                strcpy(metric_name, "Wait Time (ms)");
                metric_value = sorted[i].waiting_time;
        }
        
        // Color code by priority
        if (sorted[i].priority == 1) {
            setConsoleColor(COLOR_CRITICAL);
        } else if (sorted[i].priority == 2) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_LOW);
        }
        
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
    printf("CRITICAL PROCESS IMPACT ANALYSIS (Priority on Windows):\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    
    // P1 Analysis
    printf("P1 - Live Video Encoding (Priority 1):\n");
    printf("  • End-to-end Latency: %.1f ms\n", result->p1_encoding_latency);
    if (result->p1_encoding_latency > MAX_LATENCY_THRESHOLD) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: MODERATE LATENCY - Windows overheads still present\n");
        printf("  • BUT: No starvation (unlike SJF) - always runs before P3-P6\n");
        printf("  • Estimated Frames Dropped: %d\n", result->total_frames_dropped);
    } else if (result->p1_encoding_latency > 30) {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: GOOD LATENCY - Priority enforcement protects critical task\n");
    } else {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: EXCELLENT LATENCY - Priority + Windows overheads manageable\n");
    }
    setConsoleColor(COLOR_RESET);
    
    // P2 Analysis
    printf("\nP2 - Video Buffering & Delivery (Priority 1):\n");
    printf("  • Scheduling Jitter: %.1f ms (Windows adds %.1fms baseline)\n", 
           result->p2_buffering_jitter, WINDOWS_SCHED_JITTER);
    if (result->p2_buffering_jitter > MAX_JITTER_THRESHOLD) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: MODERATE JITTER - Windows jitter dominates but priority\n");
        printf("    ensures no starvation from lower-priority processes\n");
        printf("  • Estimated Buffering Events: %d\n", result->total_buffering_events);
    } else if (result->p2_buffering_jitter > 20) {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: ACCEPTABLE JITTER - Priority protection effective\n");
    } else {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: LOW JITTER - Good performance for critical task\n");
    }
    setConsoleColor(COLOR_RESET);
    
    // P4 Analysis (Lowest priority)
    printf("\nP4 - Analytics Service (Priority 3):\n");
    printf("  • Waiting Time: %d ms\n", sorted[3].waiting_time);
    if (sorted[3].waiting_time > 40) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: LONG WAIT - Starvation risk for low-priority background tasks\n");
        printf("  • Must wait for ALL priority 1/2 processes to complete first\n");
    } else {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: ACCEPTABLE DELAY - Background task tolerates wait\n");
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("Overall Quality of Experience (QoE): %.1f/100\n", result->overall_qoe);
    printf("Priority Scheduling Tradeoffs on Windows:\n");
    setConsoleColor(COLOR_RESET);
    printf("--------------------------------------------------------------\n");
    printf("✓ CRITICAL ADVANTAGE: Eliminates starvation for P1/P2 (vs SJF)\n");
    printf("✓ Predictable execution order based on business priorities\n");
    printf("✗ Low-priority processes (P4) experience extended waiting times\n");
    printf("✗ Windows overheads still degrade absolute performance (vs Linux)\n");
    
    if (result->overall_qoe > 85) {
        setConsoleColor(COLOR_LOW);
        printf("\nWindows Priority Performance: GOOD - Ideal for critical workloads\n");
        printf("Recommended when P1/P2 protection is paramount\n");
    } else if (result->overall_qoe > 75) {
        setConsoleColor(COLOR_HIGH);
        printf("\nWindows Priority Performance: ACCEPTABLE - Balanced approach\n");
        printf("Better than SJF for real-time tasks, but Windows overheads remain\n");
    } else {
        setConsoleColor(COLOR_CRITICAL);
        printf("\nWindows Priority Performance: FAIR - Overheads still significant\n");
        printf("Consider Linux for lower absolute latency/jitter requirements\n");
    }
    setConsoleColor(COLOR_RESET);
}