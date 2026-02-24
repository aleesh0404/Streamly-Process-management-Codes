/*
 * ============================================================================
 * STREMLY BACKEND - CPU SCHEDULING SIMULATOR (WINDOWS PLATFORM)
 * ============================================================================
 * 
 * SEMI-PRACTICAL MODEL EXPLANATION:
 * This simulation implements the FCFS (First-Come, First-Served) scheduling
 * algorithm for Streamly's video streaming backend. While the core FCFS
 * algorithm remains identical across platforms, the performance results
 * differ due to Windows-specific kernel overheads that reflect real-world
 * operational characteristics:
 * 
 * Windows Kernel Constants:
 * - Context Switch: 8.5µs (higher due to thread-based architecture)
 * - Scheduling Jitter: 1.2ms (additional variability)
 * - Interrupt Latency: 45µs 
 * - IPC Overhead: 0.9 GB/s throughput
 * 
 * These constants simulate the actual performance degradation Streamly would
 * experience on Windows servers compared to Linux, particularly affecting
 * real-time video processing tasks (P1, P2).
 * 
 * Company: Streamly
 * Scenario: Live video streaming platform with real-time processing requirements
 * Algorithm: Non-Preemptive FCFS Scheduling
 * Platform: Windows Server 2022
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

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
    int priority;           // Priority (1 = highest)
    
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
} Process;

// ============================================================================
// PERFORMANCE RESULTS STRUCTURE
// ============================================================================
typedef struct {
    char algorithm[20];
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
void simulateFCFS(Process processes[], PerformanceResult *result);
void applyWindowsOverhead(Process *process, int is_first_process);
void calculateStreamingMetrics(Process *process, int completion_time);
double estimateQoE(Process *process);
void displaySchedulingResults(Process processes[], PerformanceResult *result);
void displayPerformanceAnalysis(Process processes[], PerformanceResult *result);
void displayGanttChart(int time_slots[], int process_ids[], int count);
void pauseForUser();
void displayWindowsCharacteristics();

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    Process processes[NUM_PROCESSES];
    PerformanceResult result;
    int choice;
    
    // Set console title
    SetConsoleTitle("Streamly Backend - FCFS Scheduling (Windows)");
    
    clearScreen();
    displayHeader();
    displayScenario();
    
    loadProcessData(processes);
    
    // Main program loop
    while (1) {
        printf("\n");
        setConsoleColor(COLOR_TITLE);
        printf("╔══════════════════════════════════════════════════════════════════╗\n");
        printf("║                     MAIN MENU - WINDOWS PLATFORM               ║\n");
        printf("╚══════════════════════════════════════════════════════════════════╝\n");
        setConsoleColor(COLOR_RESET);
        
        printf("\n1. Display Process Table (Table 8)\n");
        printf("2. Display Performance Metrics (Table 10)\n");
        printf("3. Run FCFS Scheduling Simulation\n");
        printf("4. Display Windows Performance Characteristics\n");
        printf("5. Exit Program\n");
        
        setConsoleColor(COLOR_TITLE);
        printf("\nEnter your choice (1-5): ");
        setConsoleColor(COLOR_RESET);
        scanf("%d", &choice);
        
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
                printf("╔══════════════════════════════════════════════════════════════════╗\n");
                printf("║               FCFS SCHEDULING SIMULATION - WINDOWS            ║\n");
                printf("╚══════════════════════════════════════════════════════════════════╝\n");
                setConsoleColor(COLOR_RESET);
                
                // Reset process states
                loadProcessData(processes);
                simulateFCFS(processes, &result);
                displaySchedulingResults(processes, &result);
                displayPerformanceAnalysis(processes, &result);
                break;
                
            case 4:
                displayWindowsCharacteristics();
                break;
                
            case 5:
                setConsoleColor(COLOR_TITLE);
                printf("\nThank you for using Streamly Scheduling Simulator!\n");
                printf("Windows Platform Analysis Complete.\n");
                setConsoleColor(COLOR_RESET);
                exit(0);
                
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
    getchar();
}

// ============================================================================
// DISPLAY FUNCTIONS
// ============================================================================
void displayHeader() {
    setConsoleColor(COLOR_TITLE);
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║            STREMLY BACKEND - CPU SCHEDULING SIMULATOR          ║\n");
    printf("║                     WINDOWS PLATFORM EDITION                    ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nSEMI-PRACTICAL MODEL: Identical FCFS algorithm with Windows-specific overheads\n");
    printf("Context Switch: %.1fµs | Scheduling Jitter: %.1fms | IPC Throughput: %.1f GB/s\n\n",
           WINDOWS_CONTEXT_SWITCH, WINDOWS_SCHED_JITTER, WINDOWS_IPC_THROUGHPUT);
}

void displayScenario() {
    setConsoleColor(COLOR_HIGH);
    printf("COMPANY SCENARIO: Streamly Video Streaming Platform\n");
    setConsoleColor(COLOR_RESET);
    printf("────────────────────────────────────────────────────\n");
    printf("Streamly operates a platform delivering thousands of live and\n");
    printf("on-demand video streams simultaneously. The backend must handle:\n");
    printf("• Real-time video encoding (P1)\n");
    printf("• Video buffering and delivery (P2)\n");
    printf("• Streaming session management (P3)\n");
    printf("• Analytics and reporting (P4)\n");
    printf("• Content validation (P5)\n");
    printf("• User authentication (P6)\n\n");
}

void displayWindowsCharacteristics() {
    setConsoleColor(COLOR_TITLE);
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║            WINDOWS KERNEL CHARACTERISTICS                       ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\nWindows Server 2022 Performance Profile:\n");
    printf("─────────────────────────────────────────\n");
    printf("• Context Switch Time:     %.1f microseconds\n", WINDOWS_CONTEXT_SWITCH);
    printf("  - Thread-based architecture overhead\n");
    printf("  - Higher than Linux due to thread management\n\n");
    
    printf("• Scheduling Jitter:       %.1f milliseconds\n", WINDOWS_SCHED_JITTER);
    printf("  - Additional variability in scheduling\n");
    printf("  - Affects real-time processing consistency\n\n");
    
    printf("• Interrupt Latency:       %.0f microseconds\n", WINDOWS_INTERRUPT_LATENCY);
    printf("  - Time to respond to hardware interrupts\n");
    printf("  - Impacts I/O bound processes like P2\n\n");
    
    printf("• IPC Throughput:          %.1f GB/s\n", WINDOWS_IPC_THROUGHPUT);
    printf("  - Inter-process communication bandwidth\n");
    printf("  - Lower than Linux affects process coordination\n\n");
    
    setConsoleColor(COLOR_CRITICAL);
    printf("Impact on Streamly Services:\n");
    setConsoleColor(COLOR_RESET);
    printf("• P1 (Encoding): Higher latency → More dropped frames\n");
    printf("• P2 (Buffering): Higher jitter → More frequent buffering\n");
    printf("• Overall: Reduced Quality of Experience for viewers\n");
}

// ============================================================================
// PROCESS DATA MANAGEMENT
// ============================================================================
void loadProcessData(Process processes[]) {
    // P1: Live video encoding service
    processes[0].pid = 1;
    strcpy(processes[0].description, "Live video encoding service");
    strcpy(processes[0].key_metric, "End-to-end processing latency");
    strcpy(processes[0].impact, "Higher latency causes visible delay and dropped frames");
    processes[0].arrival_time = 0;
    processes[0].burst_time = 12;
    processes[0].priority = 1;
    
    // P2: Video buffering and stream delivery
    processes[1].pid = 2;
    strcpy(processes[1].description, "Video buffering and stream delivery");
    strcpy(processes[1].key_metric, "Scheduling and I/O jitter");
    strcpy(processes[1].impact, "High jitter leads to unstable playback and buffering");
    processes[1].arrival_time = 1;
    processes[1].burst_time = 8;
    processes[1].priority = 1;
    
    // P3: Streaming session management service
    processes[2].pid = 3;
    strcpy(processes[2].description, "Streaming session management service");
    strcpy(processes[2].key_metric, "Response time");
    strcpy(processes[2].impact, "Delays affect stream start and session stability");
    processes[2].arrival_time = 2;
    processes[2].burst_time = 5;
    processes[2].priority = 2;
    
    // P4: Analytics and reporting service
    processes[3].pid = 4;
    strcpy(processes[3].description, "Analytics and reporting service");
    strcpy(processes[3].key_metric, "Task completion delay");
    strcpy(processes[3].impact, "Background task; tolerates higher delay");
    processes[3].arrival_time = 3;
    processes[3].burst_time = 6;
    processes[3].priority = 3;
    
    // P5: Content ingestion & format validation
    processes[4].pid = 5;
    strcpy(processes[4].description, "Content ingestion & format validation");
    strcpy(processes[4].key_metric, "Validation throughput");
    strcpy(processes[4].impact, "Delays content availability");
    processes[4].arrival_time = 4;
    processes[4].burst_time = 7;
    processes[4].priority = 2;
    
    // P6: User authentication & access control
    processes[5].pid = 6;
    strcpy(processes[5].description, "User authentication & access control");
    strcpy(processes[5].key_metric, "Auth response time");
    strcpy(processes[5].impact, "Delays user login and access");
    processes[5].arrival_time = 5;
    processes[5].burst_time = 4;
    processes[5].priority = 2;
    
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
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║                TABLE 8: PROCESS PARAMETERS                      ║\n");
    printf("║           Lower priority number = Higher priority               ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-40s %-12s %-10s %-8s\n", 
           "PID", "Description", "Arrival(ms)", "Burst(ms)", "Priority");
    setConsoleColor(COLOR_RESET);
    printf("──────────────────────────────────────────────────────────────────────\n");
    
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
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║           TABLE 10: PERFORMANCE METRICS & IMPACT               ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-40s %-30s %-40s\n", 
           "Process", "Key Metric", "Impact in Streamly Scenario");
    setConsoleColor(COLOR_RESET);
    printf("────────────────────────────────────────────────────────────────────────────────────────────────\n");
    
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
// WINDOWS OVERHEAD SIMULATION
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
// STREAMING METRICS CALCULATION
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
// FCFS SCHEDULING ALGORITHM
// ============================================================================
void simulateFCFS(Process processes[], PerformanceResult *result) {
    int current_time = 0;
    int gantt_times[100], gantt_pids[100], gantt_count = 0;
    
    printf("\nFCFS Scheduling Execution Sequence:\n");
    printf("───────────────────────────────────\n\n");
    
    // Sort processes by arrival time (FCFS)
    for (int i = 0; i < NUM_PROCESSES - 1; i++) {
        for (int j = 0; j < NUM_PROCESSES - i - 1; j++) {
            if (processes[j].arrival_time > processes[j + 1].arrival_time) {
                Process temp = processes[j];
                processes[j] = processes[j + 1];
                processes[j + 1] = temp;
            }
        }
    }
    
    // Execute processes in FCFS order in windows environment
    for (int i = 0; i < NUM_PROCESSES; i++) {
        // If CPU is idle, jump to arrival time
        if (current_time < processes[i].arrival_time) {
            current_time = processes[i].arrival_time;
        }
        
        // Record start time and response time
        processes[i].start_time = current_time;
        processes[i].response_time = current_time - processes[i].arrival_time;
        
        // Apply Windows-specific overhead
        applyWindowsOverhead(&processes[i], (i == 0));
        
        printf("Time %3d ms: ", current_time);
        setConsoleColor(COLOR_CRITICAL);
        printf("START ");
        setConsoleColor(COLOR_RESET);
        printf("P%d (%s)\n", processes[i].pid, processes[i].description);
        
        // Add to Gantt chart
        for (int j = 0; j < processes[i].burst_time; j++) {
            gantt_times[gantt_count] = current_time + j;
            gantt_pids[gantt_count] = processes[i].pid;
            gantt_count++;
        }
        
        // Execute the process (non-preemptive)
        current_time += processes[i].burst_time;
        
        // Record completion and calculate times
        processes[i].completion_time = current_time;
        processes[i].turnaround_time = processes[i].completion_time - processes[i].arrival_time;
        processes[i].waiting_time = processes[i].turnaround_time - processes[i].burst_time;
        
        // Calculate streaming-specific metrics
        calculateStreamingMetrics(&processes[i], current_time);
        
        printf("Time %3d ms: ", current_time);
        setConsoleColor(COLOR_LOW);
        printf("COMPLETE ");
        setConsoleColor(COLOR_RESET);
        printf("P%d | Wait: %dms | Response: %dms\n\n", 
               processes[i].pid, processes[i].waiting_time, processes[i].response_time);
    }
    
    // Display Gantt chart
    displayGanttChart(gantt_times, gantt_pids, gantt_count);
    
    // Calculate performance results
    strcpy(result->algorithm, "FCFS (Windows)");
    result->avg_turnaround = 0;
    result->avg_waiting = 0;
    result->avg_response = 0;
    result->total_context_switches = 0;
    result->total_overhead_ms = 0;
    result->p1_encoding_latency = processes[0].actual_latency;
    result->p2_buffering_jitter = processes[1].actual_jitter;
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
            result->total_frames_dropped = processes[i].frames_dropped;
        } else if (processes[i].pid == 2) {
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
void displayGanttChart(int time_slots[], int process_ids[], int count) {
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("GANTT CHART - Execution Timeline:\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n┌");
    for (int i = 0; i < 20; i++) printf("─");
    printf("┐\n");
    
    printf("│");
    int i = 0;
    while (i < count) {
        int current_pid = process_ids[i];
        int duration = 0;
        
        while (i < count && process_ids[i] == current_pid) {
            duration++;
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
        
        printf(" P%d ", current_pid);
        for (int j = 0; j < duration - 4; j++) printf(" ");
        setConsoleColor(COLOR_RESET);
    }
    printf("│\n");
    
    printf("└");
    for (int i = 0; i < 20; i++) printf("─");
    printf("┘\n");
    
    printf("0");
    for (int i = 1; i <= time_slots[count-1] + 1; i++) {
        if (i % 5 == 0) printf("%5d", i);
    }
    printf("\n\n");
}

void displaySchedulingResults(Process processes[], PerformanceResult *result) {
    setConsoleColor(COLOR_TITLE);
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║                  SCHEDULING RESULTS - FCFS                      ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-35s %-8s %-8s %-8s %-8s %-8s\n",
           "PID", "Process", "Start", "Finish", "Wait", "TAT", "Resp");
    setConsoleColor(COLOR_RESET);
    printf("─────────────────────────────────────────────────────────────────────────\n");
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        // Color code by priority
        if (processes[i].priority == 1) {
            setConsoleColor(COLOR_CRITICAL);
        } else if (processes[i].priority == 2) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_LOW);
        }
        
        printf("P%-3d %-35s %-8d %-8d %-8d %-8d %-8d\n",
               processes[i].pid,
               processes[i].description,
               processes[i].start_time,
               processes[i].completion_time,
               processes[i].waiting_time,
               processes[i].turnaround_time,
               processes[i].response_time);
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("Average Performance Metrics:\n");
    setConsoleColor(COLOR_RESET);
    printf("─────────────────────────────\n");
    printf("Average Waiting Time:     %.2f ms\n", result->avg_waiting);
    printf("Average Turnaround Time:  %.2f ms\n", result->avg_turnaround);
    printf("Average Response Time:    %.2f ms\n", result->avg_response);
    
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("Windows Platform Overhead:\n");
    setConsoleColor(COLOR_RESET);
    printf("───────────────────────────\n");
    printf("Total Context Switches:   %d\n", result->total_context_switches);
    printf("Context Switch Overhead:  %.3f ms (%.1f µs each)\n", 
           result->total_context_switches * WINDOWS_CONTEXT_SWITCH / 1000.0,
           WINDOWS_CONTEXT_SWITCH);
    printf("Total Windows Overhead:   %.3f ms\n", result->total_overhead_ms);
}

void displayPerformanceAnalysis(Process processes[], PerformanceResult *result) {
    setConsoleColor(COLOR_TITLE);
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║          TABLE 10 PERFORMANCE ANALYSIS - STREMLY              ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_HIGH);
    printf("%-4s %-35s %-20s %-12s %-8s\n",
           "PID", "Process", "Key Metric", "Value", "QoE");
    setConsoleColor(COLOR_RESET);
    printf("─────────────────────────────────────────────────────────────────────────────\n");
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        double metric_value = 0;
        char metric_name[30];
        
        switch (processes[i].pid) {
            case 1:
                strcpy(metric_name, "Latency (ms)");
                metric_value = processes[i].actual_latency;
                break;
            case 2:
                strcpy(metric_name, "Jitter (ms)");
                metric_value = processes[i].actual_jitter;
                break;
            case 3:
                strcpy(metric_name, "Response (ms)");
                metric_value = processes[i].actual_response;
                break;
            case 4:
                strcpy(metric_name, "Delay (ms)");
                metric_value = processes[i].actual_delay;
                break;
            default:
                strcpy(metric_name, "Wait Time (ms)");
                metric_value = processes[i].waiting_time;
        }
        
        // Color code by priority
        if (processes[i].priority == 1) {
            setConsoleColor(COLOR_CRITICAL);
        } else if (processes[i].priority == 2) {
            setConsoleColor(COLOR_HIGH);
        } else {
            setConsoleColor(COLOR_LOW);
        }
        
        printf("P%-3d %-35s %-20s %-12.1f %-8.1f\n",
               processes[i].pid,
               processes[i].description,
               metric_name,
               metric_value,
               processes[i].qoe_score);
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_CRITICAL);
    printf("CRITICAL PROCESS IMPACT ANALYSIS:\n");
    setConsoleColor(COLOR_RESET);
    printf("─────────────────────────────────\n");
    
    // P1 Analysis
    printf("P1 - Live Video Encoding:\n");
    printf("  • End-to-end Latency: %.1f ms\n", result->p1_encoding_latency);
    if (result->p1_encoding_latency > MAX_LATENCY_THRESHOLD) {
        setConsoleColor(COLOR_CRITICAL);
        printf("  • IMPACT: HIGH LATENCY - Visible delay to viewers\n");
        printf("  • Estimated Frames Dropped: %d\n", result->total_frames_dropped);
    } else if (result->p1_encoding_latency > 30) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: MODERATE LATENCY - Some delay noticeable\n");
    } else {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: ACCEPTABLE LATENCY - Good streaming quality\n");
    }
    setConsoleColor(COLOR_RESET);
    
    // P2 Analysis
    printf("\nP2 - Video Buffering & Delivery:\n");
    printf("  • Scheduling Jitter: %.1f ms\n", result->p2_buffering_jitter);
    if (result->p2_buffering_jitter > MAX_JITTER_THRESHOLD) {
        setConsoleColor(COLOR_CRITICAL);
        printf("  • IMPACT: HIGH JITTER - Frequent buffering during playback\n");
        printf("  • Estimated Buffering Events: %d\n", result->total_buffering_events);
    } else if (result->p2_buffering_jitter > 20) {
        setConsoleColor(COLOR_HIGH);
        printf("  • IMPACT: MODERATE JITTER - Occasional buffering\n");
    } else {
        setConsoleColor(COLOR_LOW);
        printf("  • IMPACT: LOW JITTER - Smooth playback experience\n");
    }
    setConsoleColor(COLOR_RESET);
    
    printf("\n");
    setConsoleColor(COLOR_TITLE);
    printf("Overall Quality of Experience (QoE): %.1f/100\n", result->overall_qoe);
    if (result->overall_qoe > 80) {
        printf("Windows Performance: GOOD for streaming\n");
    } else if (result->overall_qoe > 60) {
        printf("Windows Performance: ACCEPTABLE with limitations\n");
    } else {
        printf("Windows Performance: POOR - Consider Linux alternative\n");
    }
    setConsoleColor(COLOR_RESET);
}