// Process scheduling information structure (user-space)
// Used by getprocinfo() syscall

struct procinfo {
  int pid;              // Process ID
  int priority;         // Priority level (0-31)
  unsigned long ctime;  // Creation time (ticks)
  unsigned long rtime;  // Total running time (ticks)
  unsigned long wtime;  // Total waiting time (ticks)
  unsigned long stime;  // Last scheduled time (ticks)
  int num_scheduled;    // Number of times scheduled
  char name[16];        // Process name
  int state;            // Process state
};
