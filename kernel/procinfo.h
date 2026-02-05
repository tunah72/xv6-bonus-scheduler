// Process scheduling information structure
// Used by getprocinfo() syscall

struct procinfo {
  int pid;              // Process ID
  int priority;         // Priority level (0-31)
  uint64 ctime;         // Creation time (ticks)
  uint64 rtime;         // Total running time (ticks)
  uint64 wtime;         // Total waiting time (ticks)
  uint64 stime;         // Last scheduled time (ticks)
  int num_scheduled;    // Number of times scheduled
  char name[16];        // Process name
  int state;            // Process state
};
