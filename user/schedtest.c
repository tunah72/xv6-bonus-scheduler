#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "user/procinfo.h"

// Test program for kernel scheduler with timing information
// Demonstrates FCFS, Priority, and Round Robin scheduling

void print_policy_name(int policy) {
    if(policy == 0) printf("Round Robin");
    else if(policy == 1) printf("FCFS");
    else if(policy == 2) printf("Priority");
}

void workload(int id, int iterations) {
    for(int i = 0; i < iterations; i++) {
        // Busy loop
        for(volatile int j = 0; j < 100000; j++);
    }
}

int main(int argc, char *argv[]) {
    int policy;
    int num_children = 3;
    int start_time, end_time;
    
    printf("\n");
    printf("========================================================\n");
    printf("     KERNEL SCHEDULER TEST WITH TIMING METRICS          \n");
    printf("========================================================\n\n");
    
    // Get current policy
    policy = getpolicy();
    printf("Current scheduling policy: ");
    print_policy_name(policy);
    printf("\n");
    
    // Handle command line arguments
    if(argc >= 2) {
        int choice = atoi(argv[1]);
        if(choice >= 0 && choice <= 2) {
            setpolicy(choice);
            policy = choice;
            printf("Changed policy to: ");
            print_policy_name(choice);
            printf("\n");
        }
    }
    
    printf("\nCreating %d child processes with different priorities...\n", num_children);
    printf("-----------------------------------------------------------\n\n");
    
    start_time = uptime();
    
    for(int i = 0; i < num_children; i++) {
        int pid = fork();
        if(pid == 0) {
            // Child process
            int my_priority = 20 - (i * 5);  // P1=20, P2=15, P3=10
            setpriority(getpid(), my_priority);
            
            int child_start = uptime();
            printf("Child %d started (PID %d, Priority %d) at tick %d\n", 
                   i+1, getpid(), my_priority, child_start);
            
            // Do some work (different amounts)
            workload(i+1, 5 + i*3);
            
            int child_end = uptime();
            printf("Child %d finished (PID %d) at tick %d, runtime = %d ticks\n", 
                   i+1, getpid(), child_end, child_end - child_start);
            
            exit(0);
        }
        // Parent continues to next fork
    }
    
    // Wait for all children
    for(int i = 0; i < num_children; i++) {
        wait(0);
    }
    
    end_time = uptime();
    
    printf("\n-----------------------------------------------------------\n");
    printf("All processes completed.\n");
    printf("Total execution time: %d ticks\n", end_time - start_time);
    printf("\n");
    
    // Print scheduling info for current process
    struct procinfo info;
    if(getprocinfo(getpid(), &info) == 0) {
        printf("Parent process info:\n");
        printf("  PID: %d\n", info.pid);
        printf("  Priority: %d\n", info.priority);
        printf("  Times scheduled: %d\n", info.num_scheduled);
        printf("  Creation time: %ld ticks\n", info.ctime);
    }
    
    printf("\n========================================================\n");
    printf("USAGE: schedtest [policy]\n");
    printf("  0 = Round Robin (processes share CPU equally)\n");
    printf("  1 = FCFS (first process runs to completion first)\n");
    printf("  2 = Priority (higher priority runs first)\n");
    printf("========================================================\n");
    printf("\nExpected behavior:\n");
    printf("  RR: Children interleave, finish around same time\n");
    printf("  FCFS: Children finish in creation order\n");
    printf("  Priority: Child 1 (pri 20) finishes first\n\n");
    
    exit(0);
}
