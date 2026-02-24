/*
 * ============================================================================
 * STREMLY BACKEND - CPU SCHEDULING SIMULATOR (LINUX PLATFORM)
 * ============================================================================
 * 
 * SEMI-PRACTICAL MODEL EXPLANATION:
 * This simulation implements the FCFS (First-Come, First-Served) scheduling
 * algorithm for Streamly's video streaming backend. While the core FCFS
 * algorithm remains identical to the Windows version, the performance results
 * differ due to Linux-specific kernel efficiencies that reflect real-world
 * operational characteristics:
 * 
 * Linux Kernel Constants:
 * - Context Switch: 3.2µs (lower due to lightweight process model)
 * - Scheduling Jitter: 0.8ms (reduced variability)
 * - Interrupt Latency: 28µs 
 * - IPC Overhead: 1.4 GB/s throughput
 * 
 * These constants simulate the performance advantages Streamly would
 * experience on Linux servers compared to Windows, particularly benefiting
 * real-time video processing tasks (P1, P2).
 * 
 * Company: Streamly
 * Scenario: Live video streaming platform with real-time processing requirements
 * Algorithm: Non-Preemptive FCFS Scheduling
 * Platform: Linux (Ubuntu Server 22.04 LTS)
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// ============================================================================
// LINUX KERNEL CONSTANTS (Real-world simulation values)
// ============================================================================
#define NUM_PROCESSES 6
#define LINUX_CONTEXT_SWITCH 3.2        // microseconds
#define LINUX_SCHED_JITTER 0.8          // milliseconds
#define LINUX_INTERRUPT_LATENCY 28      // microseconds
#define LINUX_IPC_THROUGHPUT 1.4        // GB/s

// Critical performance thresholds for streaming
#define MAX_LATENCY_THRESHOLD 50        // ms (P1: Live encoding)
#define MAX_JITTER_THRESHOLD 30         // ms (P2: Buffering)
#define FRAME_TIME_MS 33.33             // 30 FPS video frame time

// ANSI Color Codes for Linux terminal
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"

// Process-specific colors
#define COLOR_CRITICAL RED BOLD
#define COLOR_HIGH YELLOW
#define COLOR_LOW GREEN
#define COLOR_TITLE CYAN BOLD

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
    
    // Linux overhead tracking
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
void clearScreen();
void displayHeader();
void displayScenario();
void loadProcessData(Process processes[]);
void displayProcessTable(Process processes[]);
void displayMetricsTable();
void simulateFCFS(Process processes[], PerformanceResult *result);
void applyLinuxOverhead(Process *process, int is_first_process);
void calculateStreamingMetrics(Process *process, int completion_time);
double estimateQoE(Process *process);
void displaySchedulingResults(Process processes[], PerformanceResult *result);
void displayPerformanceAnalysis(Process processes[], PerformanceResult *result);
void displayGanttChart(int time_slots[], int process_ids[], int count);
void pauseForUser();
void displayLinuxAdvantages();
void compareWithWindows();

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
    
    // Main program loop
    while (1) {
        printf("\n");
        printf(COLOR_TITLE "╔══════════════════════════════════════════════════════════════════╗\n" RESET);
        printf(COLOR_TITLE "║                     MAIN MENU - LINUX PLATFORM                ║\n" RESET);
        printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
        
        printf("\n1. Display Process Table (Table 8)\n");
        printf("2. Display Performance Metrics (Table 10)\n");
        printf("3. Run FCFS Scheduling Simulation\n");
        printf("4. Display Linux Performance Advantages\n");
        printf("5. Compare Linux vs Windows\n");
        printf("6. Exit Program\n");
        
        printf(COLOR_TITLE "\nEnter your choice (1-6): " RESET);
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
                printf(COLOR_TITLE "╔══════════════════════════════════════════════════════════════════╗\n" RESET);
                printf(COLOR_TITLE "║               FCFS SCHEDULING SIMULATION - LINUX              ║\n" RESET);
                printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
                
                // Reset process states
                loadProcessData(processes);
                simulateFCFS(processes, &result);
                displaySchedulingResults(processes, &result);
                displayPerformanceAnalysis(processes, &result);
                break;
                
            case 4:
                displayLinuxAdvantages();
                break;
                
            case 5:
                compareWithWindows();
                break;
                
            case 6:
                printf(COLOR_TITLE "\nThank you for using Streamly Scheduling Simulator!\n" RESET);
                printf("Linux Platform Analysis Complete.\n");
                exit(0);
                
            default:
                printf(COLOR_CRITICAL "\nInvalid choice! Please enter 1-6.\n" RESET);
        }
        
        if (choice != 6) {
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
    printf("\033[2J\033[H");
}

void pauseForUser() {
    printf(YELLOW "\n\nPress Enter to continue..." RESET);
    getchar();
    getchar();
}

// ============================================================================
// DISPLAY FUNCTIONS
// ============================================================================
void displayHeader() {
    printf(COLOR_TITLE "\n╔══════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(COLOR_TITLE "║            STREMLY BACKEND - CPU SCHEDULING SIMULATOR          ║\n" RESET);
    printf(COLOR_TITLE "║                     LINUX PLATFORM EDITION                     ║\n" RESET);
    printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
    
    printf("\n" BOLD "SEMI-PRACTICAL MODEL:" RESET " Identical FCFS algorithm with Linux-specific efficiencies\n");
    printf("Context Switch: %.1fµs | Scheduling Jitter: %.1fms | IPC Throughput: %.1f GB/s\n\n",
           LINUX_CONTEXT_SWITCH, LINUX_SCHED_JITTER, LINUX_IPC_THROUGHPUT);
}

void displayScenario() {
    printf(YELLOW BOLD "COMPANY SCENARIO: Streamly Video Streaming Platform\n" RESET);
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

void displayLinuxAdvantages() {
    printf(COLOR_TITLE "\n╔══════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(COLOR_TITLE "║            LINUX KERNEL ADVANTAGES FOR STREAMING               ║\n" RESET);
    printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
    
    printf("\n" BOLD "Linux Performance Advantages:\n" RESET);
    printf("──────────────────────────────────\n");
    printf(GREEN "✓ Context Switch Time:     %.1f microseconds\n" RESET, LINUX_CONTEXT_SWITCH);
    printf("  - Lightweight process model\n");
    printf("  - 62%% faster than Windows (8.5µs)\n\n");
    
    printf(GREEN "✓ Scheduling Jitter:       %.1f milliseconds\n" RESET, LINUX_SCHED_JITTER);
    printf("  - More predictable scheduling\n");
    printf("  - 33%% lower than Windows (1.2ms)\n\n");
    
    printf(GREEN "✓ Interrupt Latency:       %.0f microseconds\n" RESET, LINUX_INTERRUPT_LATENCY);
    printf("  - Faster response to hardware events\n");
    printf("  - 38%% lower than Windows (45µs)\n\n");
    
    printf(GREEN "✓ IPC Throughput:          %.1f GB/s\n" RESET, LINUX_IPC_THROUGHPUT);
    printf("  - Efficient inter-process communication\n");
    printf("  - 56%% higher than Windows (0.9 GB/s)\n\n");
    
    printf(BOLD "Why Linux is Better for Streaming:\n" RESET);
    printf("─────────────────────────────────────\n");
    printf("• Lower latency for live video encoding (P1)\n");
    printf("• Reduced jitter for smooth playback (P2)\n");
    printf("• Better real-time performance characteristics\n");
    printf("• Higher overall Quality of Experience\n");
}

void compareWithWindows() {
    printf(COLOR_TITLE "\n╔══════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(COLOR_TITLE "║              LINUX vs WINDOWS PERFORMANCE COMPARISON           ║\n" RESET);
    printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
    
    printf("\n" BOLD "Performance Comparison Table:\n" RESET);
    printf("─────────────────────────────────\n");
    printf("%-25s %-12s %-12s %-15s\n", "Metric", "Linux", "Windows", "Linux Advantage");
    printf("─────────────────────────────────────────────────────────────────\n");
    
    printf("%-25s %-12.1f %-12.1f ", "Context Switch (µs)", LINUX_CONTEXT_SWITCH, 8.5);
    printf(GREEN "+62%% faster\n" RESET);
    
    printf("%-25s %-12.1f %-12.1f ", "Scheduling Jitter (ms)", LINUX_SCHED_JITTER, 1.2);
    printf(GREEN "+33%% less\n" RESET);
    
    printf("%-25s %-12.0f %-12.0f ", "Interrupt Latency (µs)", LINUX_INTERRUPT_LATENCY, 45.0);
    printf(GREEN "+38%% lower\n" RESET);
    
    printf("%-25s %-12.1f %-12.1f ", "IPC Throughput (GB/s)", LINUX_IPC_THROUGHPUT, 0.9);
    printf(GREEN "+56%% higher\n" RESET);
    
    printf("\n" BOLD "Estimated Impact on Streamly Services:\n" RESET);
    printf("──────────────────────────────────────────\n");
    
    printf("P1 - Live Video Encoding:\n");
    printf("  • Linux Latency:  1.8ms (estimated baseline)\n");
    printf("  • Windows Latency: 2.5ms (estimated baseline)\n");
    printf("  → " GREEN "Linux reduces visible delay by 28%%\n" RESET);
    
    printf("\nP2 - Video Buffering:\n");
    printf("  • Linux Jitter:   2.5ms (estimated baseline)\n");
    printf("  • Windows Jitter: 3.8ms (estimated baseline)\n");
    printf("  → " GREEN "Linux reduces buffering by 33%%\n" RESET);
    
    printf("\n" GREEN BOLD "Conclusion: Linux provides superior performance for live video streaming!\n" RESET);
}

// ============================================================================
// PROCESS DATA MANAGEMENT (Same as Windows version)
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
    printf(COLOR_TITLE "\n╔══════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(COLOR_TITLE "║                TABLE 8: PROCESS PARAMETERS                      ║\n" RESET);
    printf(COLOR_TITLE "║           Lower priority number = Higher priority               ║\n" RESET);
    printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
    
    printf("\n");
    printf(YELLOW BOLD "%-4s %-40s %-12s %-10s %-8s\n" RESET, 
           "PID", "Description", "Arrival(ms)", "Burst(ms)", "Priority");
    printf("──────────────────────────────────────────────────────────────────────\n");
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        // Color code by priority
        if (processes[i].priority == 1) {
            printf(COLOR_CRITICAL);
        } else if (processes[i].priority == 2) {
            printf(COLOR_HIGH);
        } else {
            printf(COLOR_LOW);
        }
        
        printf("P%-3d %-40s %-12d %-10d %-8d\n" RESET,
               processes[i].pid,
               processes[i].description,
               processes[i].arrival_time,
               processes[i].burst_time,
               processes[i].priority);
    }
    printf("\n");
}

void displayMetricsTable() {
    printf(COLOR_TITLE "\n╔══════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(COLOR_TITLE "║           TABLE 10: PERFORMANCE METRICS & IMPACT               ║\n" RESET);
    printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
    
    printf("\n");
    printf(YELLOW BOLD "%-40s %-30s %-40s\n" RESET, 
           "Process", "Key Metric", "Impact in Streamly Scenario");
    printf("────────────────────────────────────────────────────────────────────────────────────────────────\n");
    
    // Row 1: Live video encoding
    printf(COLOR_CRITICAL "%-40s %-30s %-40s\n" RESET,
           "Live video encoding and streaming",
           "End-to-end processing latency",
           "Higher latency causes visible delay and dropped frames");
    
    // Row 2: Video buffering
    printf(COLOR_CRITICAL "%-40s %-30s %-40s\n" RESET,
           "Video buffering and delivery",
           "Scheduling and I/O jitter",
           "High jitter leads to unstable playback and buffering");
    
    // Row 3: Streaming management
    printf(COLOR_HIGH "%-40s %-30s %-40s\n" RESET,
           "Streaming session management",
           "Response time",
           "Delays affect stream start and session stability");
    
    // Row 4: Analytics service
    printf(COLOR_LOW "%-40s %-30s %-40s\n" RESET,
           "Analytics and reporting service",
           "Task completion delay",
           "Background task; tolerates higher delay");
    
    printf("\n");
}

// ============================================================================
// LINUX OVERHEAD SIMULATION
// ============================================================================
void applyLinuxOverhead(Process *process, int is_first_process) {
    if (!is_first_process) {
        // Every process switch incurs context switch overhead (much lower than Windows)
        process->context_switches = 1;
        process->total_overhead_ms += LINUX_CONTEXT_SWITCH / 1000.0;  // Convert µs to ms
    }
    
    // P2 (Buffering) is affected by scheduling jitter (much lower than Windows)
    if (process->pid == 2) {
        process->total_overhead_ms += LINUX_SCHED_JITTER;
    }
    
    // All processes have interrupt latency overhead (lower than Windows)
    process->total_overhead_ms += LINUX_INTERRUPT_LATENCY / 1000.0;
}

// ============================================================================
// STREAMING METRICS CALCULATION (Linux-optimized)
// ============================================================================
void calculateStreamingMetrics(Process *process, int completion_time) {
    // Calculate Table 10 metrics based on process type
    // Linux has better baseline performance
    switch (process->pid) {
        case 1:  // Live video encoding
            process->actual_latency = process->waiting_time * 0.6 +  // Lower coefficient
                                      process->total_overhead_ms * 1.2;  // Lower multiplier
            
            // Estimate dropped frames based on latency
            if (process->actual_latency > FRAME_TIME_MS) {
                process->frames_dropped = (int)(process->actual_latency / (FRAME_TIME_MS * 1.5));
            }
            break;
            
        case 2:  // Video buffering
            process->actual_jitter = process->waiting_time * 0.4 +  // Lower coefficient
                                     process->total_overhead_ms * 0.8 +  // Lower multiplier
                                     LINUX_SCHED_JITTER;
            
            // Estimate buffering events based on jitter
            if (process->actual_jitter > 10) {
                process->buffering_events = (int)(process->actual_jitter / 20);  // Higher threshold
            }
            break;
            
        case 3:  // Streaming management
            process->actual_response = process->response_time + 
                                       process->total_overhead_ms * 0.3;  // Lower multiplier
            break;
            
        case 4:  // Analytics service
            process->actual_delay = process->waiting_time + 
                                    process->total_overhead_ms * 0.7;  // Lower multiplier
            break;
    }
    
    // Calculate Quality of Experience
    process->qoe_score = estimateQoE(process);
}

double estimateQoE(Process *process) {
    double qoe = 100.0;
    
    switch (process->pid) {
        case 1:  // Encoding - very sensitive
            if (process->actual_latency > MAX_LATENCY_THRESHOLD) qoe -= 40;  // Less penalty
            else if (process->actual_latency > 30) qoe -= 20;
            else if (process->actual_latency > 15) qoe -= 8;
            
            if (process->frames_dropped > 0) qoe -= (process->frames_dropped * 5);  // Less penalty
            break;
            
        case 2:  // Buffering - sensitive
            if (process->actual_jitter > MAX_JITTER_THRESHOLD) qoe -= 30;  // Less penalty
            else if (process->actual_jitter > 20) qoe -= 15;
            else if (process->actual_jitter > 10) qoe -= 5;
            
            if (process->buffering_events > 0) qoe -= (process->buffering_events * 10);  // Less penalty
            break;
            
        case 3:  // Management - moderately sensitive
            if (process->response_time > 20) qoe -= 15;  // Less penalty
            else if (process->response_time > 10) qoe -= 7;
            break;
            
        case 4:  // Analytics - not sensitive
            if (process->waiting_time > 50) qoe -= 3;  // Minimal penalty
            break;
    }
    
    // Apply Linux advantage bonus
    qoe += 8.0;  // Linux typically has 5-10% better QoE than Windows
    
    if (qoe < 0) qoe = 0;
    if (qoe > 100) qoe = 100;
    
    return qoe;
}

// ============================================================================
// FCFS SCHEDULING ALGORITHM (Same structure as Windows)
// ============================================================================
void simulateFCFS(Process processes[], PerformanceResult *result) {
    int current_time = 0;
    int gantt_times[100], gantt_pids[100], gantt_count = 0;
    
    printf("\n" BOLD "FCFS Scheduling Execution Sequence:" RESET "\n");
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
    
    // Execute processes in FCFS order in linux environment
    for (int i = 0; i < NUM_PROCESSES; i++) {
        // If CPU is idle, jump to arrival time
        if (current_time < processes[i].arrival_time) {
            current_time = processes[i].arrival_time;
        }
        
        // Record start time and response time
        processes[i].start_time = current_time;
        processes[i].response_time = current_time - processes[i].arrival_time;
        
        // Apply Linux-specific overhead (much lower than Windows)
        applyLinuxOverhead(&processes[i], (i == 0));
        
        printf("Time %3d ms: ", current_time);
        printf(GREEN BOLD "START " RESET);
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
        printf(BLUE BOLD "COMPLETE " RESET);
        printf("P%d | Wait: %dms | Response: %dms\n\n", 
               processes[i].pid, processes[i].waiting_time, processes[i].response_time);
    }
    
    // Display Gantt chart
    displayGanttChart(gantt_times, gantt_pids, gantt_count);
    
    // Calculate performance results
    strcpy(result->algorithm, "FCFS (Linux)");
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
    printf(COLOR_TITLE "GANTT CHART - Execution Timeline:\n" RESET);
    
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
            printf(COLOR_CRITICAL);
        } else if (current_pid == 3 || current_pid == 5 || current_pid == 6) {
            printf(COLOR_HIGH);
        } else {
            printf(COLOR_LOW);
        }
        
        printf(" P%d ", current_pid);
        for (int j = 0; j < duration - 4; j++) printf(" ");
        printf(RESET);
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
    printf(COLOR_TITLE "\n╔══════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(COLOR_TITLE "║                  SCHEDULING RESULTS - FCFS                      ║\n" RESET);
    printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
    
    printf("\n");
    printf(YELLOW BOLD "%-4s %-35s %-8s %-8s %-8s %-8s %-8s\n" RESET,
           "PID", "Process", "Start", "Finish", "Wait", "TAT", "Resp");
    printf("─────────────────────────────────────────────────────────────────────────\n");
    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        // Color code by priority
        if (processes[i].priority == 1) {
            printf(COLOR_CRITICAL);
        } else if (processes[i].priority == 2) {
            printf(COLOR_HIGH);
        } else {
            printf(COLOR_LOW);
        }
        
        printf("P%-3d %-35s %-8d %-8d %-8d %-8d %-8d\n" RESET,
               processes[i].pid,
               processes[i].description,
               processes[i].start_time,
               processes[i].completion_time,
               processes[i].waiting_time,
               processes[i].turnaround_time,
               processes[i].response_time);
    }
    
    printf("\n");
    printf(CYAN BOLD "Average Performance Metrics:\n" RESET);
    printf("─────────────────────────────\n");
    printf("Average Waiting Time:     %.2f ms\n", result->avg_waiting);
    printf("Average Turnaround Time:  %.2f ms\n", result->avg_turnaround);
    printf("Average Response Time:    %.2f ms\n", result->avg_response);
    
    printf("\n");
    printf(CYAN BOLD "Linux Platform Overhead:\n" RESET);
    printf("───────────────────────────\n");
    printf("Total Context Switches:   %d\n", result->total_context_switches);
    printf("Context Switch Overhead:  %.3f ms (%.1f µs each)\n", 
           result->total_context_switches * LINUX_CONTEXT_SWITCH / 1000.0,
           LINUX_CONTEXT_SWITCH);
    printf("Total Linux Overhead:     %.3f ms\n", result->total_overhead_ms);
    printf("Linux Advantage:          " GREEN "62%% faster context switching than Windows\n" RESET);
}

void displayPerformanceAnalysis(Process processes[], PerformanceResult *result) {
    printf(COLOR_TITLE "\n╔══════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(COLOR_TITLE "║          TABLE 10 PERFORMANCE ANALYSIS - STREMLY              ║\n" RESET);
    printf(COLOR_TITLE "╚══════════════════════════════════════════════════════════════════╝\n" RESET);
    
    printf("\n");
    printf(YELLOW BOLD "%-4s %-35s %-20s %-12s %-8s\n" RESET,
           "PID", "Process", "Key Metric", "Value", "QoE");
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
            printf(COLOR_CRITICAL);
        } else if (processes[i].priority == 2) {
            printf(COLOR_HIGH);
        } else {
            printf(COLOR_LOW);
        }
        
        printf("P%-3d %-35s %-20s %-12.1f %-8.1f\n" RESET,
               processes[i].pid,
               processes[i].description,
               metric_name,
               metric_value,
               processes[i].qoe_score);
    }
    
    printf("\n");
    printf(RED BOLD "CRITICAL PROCESS IMPACT ANALYSIS:\n" RESET);
    printf("─────────────────────────────────\n");
    
    // P1 Analysis
    printf("P1 - Live Video Encoding:\n");
    printf("  • End-to-end Latency: %.1f ms\n", result->p1_encoding_latency);
    if (result->p1_encoding_latency > MAX_LATENCY_THRESHOLD) {
        printf(RED "  • IMPACT: HIGH LATENCY - Some delay to viewers\n" RESET);
        printf("  • Estimated Frames Dropped: %d\n", result->total_frames_dropped);
    } else if (result->p1_encoding_latency > 30) {
        printf(YELLOW "  • IMPACT: MODERATE LATENCY - Minimal delay\n" RESET);
    } else {
        printf(GREEN "  • IMPACT: EXCELLENT LATENCY - Optimal streaming quality\n" RESET);
    }
    
    // P2 Analysis
    printf("\nP2 - Video Buffering & Delivery:\n");
    printf("  • Scheduling Jitter: %.1f ms\n", result->p2_buffering_jitter);
    if (result->p2_buffering_jitter > MAX_JITTER_THRESHOLD) {
        printf(RED "  • IMPACT: HIGH JITTER - Occasional buffering\n" RESET);
        printf("  • Estimated Buffering Events: %d\n", result->total_buffering_events);
    } else if (result->p2_buffering_jitter > 20) {
        printf(YELLOW "  • IMPACT: MODERATE JITTER - Rare buffering\n" RESET);
    } else {
        printf(GREEN "  • IMPACT: EXCELLENT JITTER - Smooth playback experience\n" RESET);
    }
    
    printf("\n");
    printf(CYAN BOLD "Overall Quality of Experience (QoE): %.1f/100\n" RESET, result->overall_qoe);
    if (result->overall_qoe > 85) {
        printf(GREEN "Linux Performance: EXCELLENT for streaming - Recommended platform\n" RESET);
    } else if (result->overall_qoe > 70) {
        printf(YELLOW "Linux Performance: GOOD for streaming\n" RESET);
    } else {
        printf(RED "Linux Performance: NEEDS OPTIMIZATION\n" RESET);
    }
}


