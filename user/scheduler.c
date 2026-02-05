#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define MAX_PROCESSES 20
#define MAX_GANTT 100

struct Process {
    int pid;            // ID tiến trình
    int arrival_time;   // Thời gian đến
    int burst_time;     // Thời gian xử lý
    int remaining_time; // Thời gian còn lại (cho RR)
    int waiting_time;   // Thời gian chờ
    int turnaround_time; // Thời gian hoàn thành
    int completion_time; // Thời điểm kết thúc
    int start_time;     // Thời điểm bắt đầu (-1 nếu chưa bắt đầu)
};

struct GanttEntry {
    int pid;
    int start;
    int end;
};

// Helper function to copy process array
void copy_processes(struct Process *dest, struct Process *src, int n) {
    for (int i = 0; i < n; i++) {
        dest[i].pid = src[i].pid;
        dest[i].arrival_time = src[i].arrival_time;
        dest[i].burst_time = src[i].burst_time;
        dest[i].remaining_time = src[i].remaining_time;
        dest[i].waiting_time = src[i].waiting_time;
        dest[i].turnaround_time = src[i].turnaround_time;
        dest[i].completion_time = src[i].completion_time;
        dest[i].start_time = src[i].start_time;
    }
}

// Reset processes for new algorithm
void reset_processes(struct Process *procs, int n) {
    for (int i = 0; i < n; i++) {
        procs[i].remaining_time = procs[i].burst_time;
        procs[i].waiting_time = 0;
        procs[i].turnaround_time = 0;
        procs[i].completion_time = 0;
        procs[i].start_time = -1;
    }
}

// Print Gantt chart
void print_gantt_chart(struct GanttEntry *gantt, int gantt_count) {
    printf("\n=== GANTT CHART ===\n");
    
    // Top border
    printf("|");
    for (int i = 0; i < gantt_count; i++) {
        int width = (gantt[i].end - gantt[i].start) * 2;
        if (width < 4) width = 4;
        for (int j = 0; j < width; j++) printf("-");
        printf("|");
    }
    printf("\n");
    
    // Process IDs
    printf("|");
    for (int i = 0; i < gantt_count; i++) {
        int width = (gantt[i].end - gantt[i].start) * 2;
        if (width < 4) width = 4;
        int padding = (width - 2) / 2;
        for (int j = 0; j < padding; j++) printf(" ");
        printf("P%d", gantt[i].pid);
        for (int j = 0; j < width - padding - 2; j++) printf(" ");
        printf("|");
    }
    printf("\n");
    
    // Bottom border
    printf("|");
    for (int i = 0; i < gantt_count; i++) {
        int width = (gantt[i].end - gantt[i].start) * 2;
        if (width < 4) width = 4;
        for (int j = 0; j < width; j++) printf("-");
        printf("|");
    }
    printf("\n");
    
    // Timeline
    printf("%d", gantt[0].start);
    for (int i = 0; i < gantt_count; i++) {
        int width = (gantt[i].end - gantt[i].start) * 2;
        if (width < 4) width = 4;
        for (int j = 0; j < width; j++) printf(" ");
        printf("%d", gantt[i].end);
    }
    printf("\n");
}

// Print results table
void print_results(struct Process *procs, int n, const char *algo_name) {
    printf("\n=== %s RESULTS ===\n", algo_name);
    printf("+-----+-------------+------------+-----------------+---------------+\n");
    printf("| PID | Arrival Time| Burst Time | Waiting Time    | Turnaround    |\n");
    printf("+-----+-------------+------------+-----------------+---------------+\n");
    
    int total_waiting = 0;
    int total_turnaround = 0;
    
    for (int i = 0; i < n; i++) {
        printf("| P%d  |     %d       |     %d      |       %d         |      %d        |\n",
               procs[i].pid, procs[i].arrival_time, procs[i].burst_time,
               procs[i].waiting_time, procs[i].turnaround_time);
        total_waiting += procs[i].waiting_time;
        total_turnaround += procs[i].turnaround_time;
    }
    
    printf("+-----+-------------+------------+-----------------+---------------+\n");
    printf("\nAverage Waiting Time: %d.%d\n", total_waiting / n, (total_waiting * 100 / n) % 100);
    printf("Average Turnaround Time: %d.%d\n", total_turnaround / n, (total_turnaround * 100 / n) % 100);
}

// FCFS Algorithm
void fcfs(struct Process *procs, int n) {
    struct GanttEntry gantt[MAX_GANTT];
    int gantt_count = 0;
    
    reset_processes(procs, n);
    
    // Sort by arrival time (simple bubble sort)
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (procs[j].arrival_time > procs[j + 1].arrival_time) {
                struct Process temp = procs[j];
                procs[j] = procs[j + 1];
                procs[j + 1] = temp;
            }
        }
    }
    
    int current_time = 0;
    
    for (int i = 0; i < n; i++) {
        if (current_time < procs[i].arrival_time) {
            current_time = procs[i].arrival_time;
        }
        
        procs[i].start_time = current_time;
        procs[i].waiting_time = current_time - procs[i].arrival_time;
        procs[i].completion_time = current_time + procs[i].burst_time;
        procs[i].turnaround_time = procs[i].completion_time - procs[i].arrival_time;
        
        // Add to Gantt chart
        gantt[gantt_count].pid = procs[i].pid;
        gantt[gantt_count].start = current_time;
        gantt[gantt_count].end = procs[i].completion_time;
        gantt_count++;
        
        current_time = procs[i].completion_time;
    }
    
    print_gantt_chart(gantt, gantt_count);
    print_results(procs, n, "FCFS (First-Come, First-Served)");
}

// SJF Algorithm (Non-preemptive)
void sjf(struct Process *procs, int n) {
    struct GanttEntry gantt[MAX_GANTT];
    int gantt_count = 0;
    int completed[MAX_PROCESSES] = {0};
    
    reset_processes(procs, n);
    
    int current_time = 0;
    int completed_count = 0;
    
    while (completed_count < n) {
        int shortest_idx = -1;
        int shortest_burst = 999999;
        
        // Find process with shortest burst time among arrived processes
        for (int i = 0; i < n; i++) {
            if (!completed[i] && procs[i].arrival_time <= current_time) {
                if (procs[i].burst_time < shortest_burst) {
                    shortest_burst = procs[i].burst_time;
                    shortest_idx = i;
                }
            }
        }   
        
        if (shortest_idx == -1) {
            // No process available, find next arrival
            int next_arrival = 999999;
            for (int i = 0; i < n; i++) {
                if (!completed[i] && procs[i].arrival_time < next_arrival) {
                    next_arrival = procs[i].arrival_time;
                }
            }
            current_time = next_arrival;
            continue;
        }
        
        int i = shortest_idx;
        procs[i].start_time = current_time;
        procs[i].waiting_time = current_time - procs[i].arrival_time;
        procs[i].completion_time = current_time + procs[i].burst_time;
        procs[i].turnaround_time = procs[i].completion_time - procs[i].arrival_time;
        
        // Add to Gantt chart
        gantt[gantt_count].pid = procs[i].pid;
        gantt[gantt_count].start = current_time;
        gantt[gantt_count].end = procs[i].completion_time;
        gantt_count++;
        
        current_time = procs[i].completion_time;
        completed[i] = 1;
        completed_count++;
    }
    
    print_gantt_chart(gantt, gantt_count);
    print_results(procs, n, "SJF (Shortest Job First - Non-preemptive)");
}

// Round Robin Algorithm
void round_robin(struct Process *procs, int n, int quantum) {
    struct GanttEntry gantt[MAX_GANTT];
    int gantt_count = 0;
    
    reset_processes(procs, n);
    
    // Sort by arrival time first
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (procs[j].arrival_time > procs[j + 1].arrival_time) {
                struct Process temp = procs[j];
                procs[j] = procs[j + 1];
                procs[j + 1] = temp;
            }
        }
    }
    
    int current_time = 0;
    int completed_count = 0;
    int queue[MAX_PROCESSES * 10];
    int queue_front = 0, queue_rear = 0;
    int in_queue[MAX_PROCESSES] = {0};
    int next_arrival_idx = 0;
    
    // Add first process to queue
    if (n > 0) {
        current_time = procs[0].arrival_time;
        queue[queue_rear++] = 0;
        in_queue[0] = 1;
        next_arrival_idx = 1;
    }
    
    while (completed_count < n) {
        if (queue_front == queue_rear) {
            // Queue empty, find next arriving process
            if (next_arrival_idx < n) {
                current_time = procs[next_arrival_idx].arrival_time;
                queue[queue_rear++] = next_arrival_idx;
                in_queue[next_arrival_idx] = 1;
                next_arrival_idx++;
            }
            continue;
        }
        
        int i = queue[queue_front++];
        
        if (procs[i].start_time == -1) {
            procs[i].start_time = current_time;
        }
        
        int exec_time = procs[i].remaining_time;
        if (exec_time > quantum) {
            exec_time = quantum;
        }
        
        // Add to Gantt chart
        gantt[gantt_count].pid = procs[i].pid;
        gantt[gantt_count].start = current_time;
        gantt[gantt_count].end = current_time + exec_time;
        gantt_count++;
        
        current_time += exec_time;
        procs[i].remaining_time -= exec_time;
        
        // Add newly arrived processes to queue
        while (next_arrival_idx < n && procs[next_arrival_idx].arrival_time <= current_time) {
            if (!in_queue[next_arrival_idx]) {
                queue[queue_rear++] = next_arrival_idx;
                in_queue[next_arrival_idx] = 1;
            }
            next_arrival_idx++;
        }
        
        if (procs[i].remaining_time > 0) {
            // Put back in queue
            queue[queue_rear++] = i;
        } else {
            // Process completed
            procs[i].completion_time = current_time;
            procs[i].turnaround_time = procs[i].completion_time - procs[i].arrival_time;
            procs[i].waiting_time = procs[i].turnaround_time - procs[i].burst_time;
            completed_count++;
        }
    }
    
    print_gantt_chart(gantt, gantt_count);
    print_results(procs, n, "Round Robin");
    printf("Time Quantum: %d\n", quantum);
}

// Parse integer from string
int parse_int(char *buf) {
    int result = 0;
    int i = 0;
    while (buf[i] == ' ' || buf[i] == '\t') i++;
    while (buf[i] >= '0' && buf[i] <= '9') {
        result = result * 10 + (buf[i] - '0');
        i++;
    }
    return result;
}

int main(int argc, char *argv[]) {
    struct Process processes[MAX_PROCESSES];
    struct Process original[MAX_PROCESSES];
    int n = 0;
    char buf[64];
    
    printf("\n");
    printf("========================================================\n");
    printf("          CPU SCHEDULING SIMULATOR FOR XV6              \n");
    printf("========================================================\n");
    printf("  Algorithms: FCFS, SJF (Non-preemptive), Round Robin   \n");
    printf("========================================================\n\n");
    
    // Input number of processes
    printf("Enter number of processes (1-%d): ", MAX_PROCESSES);
    gets(buf, sizeof(buf));
    n = parse_int(buf);
    
    if (n <= 0 || n > MAX_PROCESSES) {
        printf("Invalid number of processes!\n");
        exit(1);
    }
    
    // Input process details
    printf("\n--- Enter Process Details ---\n");
    for (int i = 0; i < n; i++) {
        processes[i].pid = i + 1;
        
        printf("\nProcess P%d:\n", i + 1);
        
        printf("  Arrival Time: ");
        gets(buf, sizeof(buf));
        processes[i].arrival_time = parse_int(buf);
        
        printf("  Burst Time: ");
        gets(buf, sizeof(buf));
        processes[i].burst_time = parse_int(buf);
        
        processes[i].remaining_time = processes[i].burst_time;
        processes[i].waiting_time = 0;
        processes[i].turnaround_time = 0;
        processes[i].completion_time = 0;
        processes[i].start_time = -1;
    }
    
    // Save original processes
    copy_processes(original, processes, n);
    
    // Menu loop
    while (1) {
        printf("\n========================================================\n");
        printf("                    SELECT ALGORITHM                     \n");
        printf("========================================================\n");
        printf("  1. FCFS (First-Come, First-Served)\n");
        printf("  2. SJF (Shortest Job First - Non-preemptive)\n");
        printf("  3. Round Robin (RR)\n");
        printf("  4. Run All Algorithms\n");
        printf("  5. Exit\n");
        printf("========================================================\n");
        printf("Your choice: ");
        
        gets(buf, sizeof(buf));
        int choice = parse_int(buf);
        
        switch (choice) {
            case 1:
                copy_processes(processes, original, n);
                fcfs(processes, n);
                break;
                
            case 2:
                copy_processes(processes, original, n);
                sjf(processes, n);
                break;
                
            case 3: {
                int quantum;
                printf("Enter Time Quantum: ");
                gets(buf, sizeof(buf));
                quantum = parse_int(buf);
                if (quantum <= 0) {
                    printf("Invalid quantum! Using default value 2.\n");
                    quantum = 2;
                }
                copy_processes(processes, original, n);
                round_robin(processes, n, quantum);
                break;
            }
                
            case 4: {
                int quantum;
                printf("Enter Time Quantum for Round Robin: ");
                gets(buf, sizeof(buf));
                quantum = parse_int(buf);
                if (quantum <= 0) quantum = 2;
                
                printf("\n\n====== RUNNING ALL ALGORITHMS ======\n");
                
                copy_processes(processes, original, n);
                fcfs(processes, n);
                
                copy_processes(processes, original, n);
                sjf(processes, n);
                
                copy_processes(processes, original, n);
                round_robin(processes, n, quantum);
                break;
            }
                
            case 5:
                printf("\nGoodbye!\n");
                exit(0);
                
            default:
                printf("Invalid choice! Please try again.\n");
        }
    }
    
    exit(0);
}
