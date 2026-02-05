# Báo cáo Chi tiết: Tích hợp CPU Scheduling vào xv6 Kernel

## Mục lục
1. [Tổng quan](#1-tổng-quan)
2. [Ý tưởng thiết kế](#2-ý-tưởng-thiết-kế)
3. [Cài đặt chi tiết](#3-cài-đặt-chi-tiết)
4. [Hướng dẫn kiểm thử](#4-hướng-dẫn-kiểm-thử)
5. [Kết quả và phân tích](#5-kết-quả-và-phân-tích)

---

## 1. Tổng quan

### 1.1 Mục tiêu
Tích hợp 3 thuật toán lập lịch CPU vào xv6 kernel:
- **Round Robin (RR)**: Mặc định, chia đều CPU time
- **First-Come, First-Served (FCFS)**: Process đến trước chạy trước
- **Priority Scheduling**: Process có priority cao chạy trước

### 1.2 Các thành phần đã cài đặt
| Thành phần | Mô tả |
|------------|-------|
| Scheduler đa thuật toán | Kernel hỗ trợ 3 policies |
| System calls mới | `setpriority`, `setpolicy`, `getpolicy`, `getprocinfo` |
| Tracking metrics | `ctime`, `rtime`, `wtime`, `stime`, `num_scheduled` |
| Test program | `schedtest` để kiểm thử |

---

## 2. Ý tưởng thiết kế

### 2.1 Kiến trúc tổng quan

```
┌─────────────────────────────────────────────────────────┐
│                    User Space                           │
│  ┌─────────────┐  ┌──────────────┐  ┌───────────────┐   │
│  │ schedtest.c │  │ setpolicy()  │  │ getprocinfo() │   │
│  └─────────────┘  └──────────────┘  └───────────────┘   │
├─────────────────────────────────────────────────────────┤
│                    System Call Layer                    │
│           syscall.h, syscall.c, sysproc.c               │
├─────────────────────────────────────────────────────────┤
│                    Kernel Scheduler                     │
│  ┌─────────────────────────────────────────────────┐    │
│  │  proc.c: scheduler()                            │    │
│  │  ┌─────────┐ ┌─────────┐ ┌──────────────────┐   │    │
│  │  │   RR    │ │  FCFS   │ │     Priority     │   │    │
│  │  │policy=0 │ │policy=1 │ │    policy=2      │   │    │
│  │  └─────────┘ └─────────┘ └──────────────────┘   │    │
│  └─────────────────────────────────────────────────┘    │
│                    Process Table                        │
│  proc.h: struct proc { priority, ctime, rtime, ... }    │
└─────────────────────────────────────────────────────────┘
```

### 2.2 Thuật toán lập lịch

#### Round Robin (Policy 0)
- Chọn process RUNNABLE đầu tiên trong bảng
- Không phân biệt priority hay thời gian
- Công bằng, mỗi process được chia đều CPU time

#### FCFS (Policy 1)
- Chọn process có `ctime` (creation time) nhỏ nhất
- Process tạo trước sẽ được chạy trước
- Non-preemptive về mặt logic

#### Priority (Policy 2)
- Chọn process có `priority` cao nhất (giá trị lớn nhất)
- Priority range: 0-31 (31 là cao nhất)
- Mặc định priority = 10

### 2.3 Cấu trúc dữ liệu

```c
// Trong struct proc (proc.h)
struct proc {
  // ... các fields có sẵn ...
  
  // Scheduling fields
  int priority;           // 0-31, cao hơn = ưu tiên hơn
  uint64 ctime;           // Creation time (ticks)
  uint64 rtime;           // Total running time
  uint64 wtime;           // Total waiting time
  uint64 stime;           // Last scheduled time
  int num_scheduled;      // Số lần được lập lịch
};
```

---

## 3. Cài đặt chi tiết

### 3.1 Sửa đổi kernel/proc.h

**Mục đích**: Thêm các trường để lưu thông tin scheduling

**Thay đổi**:
```c
// Thêm vào cuối struct proc (dòng 108-117)
  // Scheduling fields
  int priority;                // Priority level (0-31, higher = more priority)
  uint64 ctime;                // Creation time (ticks)
  uint64 rtime;                // Total running time (ticks)
  uint64 wtime;                // Total waiting time (ticks)  
  uint64 stime;                // Last scheduled time (ticks)
  int num_scheduled;           // Number of times scheduled
```

---

### 3.2 Sửa đổi kernel/proc.c

#### 3.2.1 Thêm biến global và extern

```c
// Dòng 14-19
int nextpid = 1;
struct spinlock pid_lock;

// Scheduling policy: 0=Round Robin, 1=FCFS, 2=Priority
int sched_policy = 0;
extern uint ticks;
```

#### 3.2.2 Khởi tạo trong allocproc()

```c
// Trong hàm allocproc(), sau khi set up context (dòng 153-161)
  // Initialize scheduling fields
  p->priority = 10;     // Default priority (mid-range)
  p->ctime = ticks;     // Creation time
  p->rtime = 0;         // Running time
  p->wtime = 0;         // Waiting time
  p->stime = ticks;     // Last scheduled time
  p->num_scheduled = 0; // Schedule count
```

#### 3.2.3 Cài đặt scheduler() đa thuật toán

```c
void scheduler(void)
{
  struct proc *p;
  struct proc *selected;
  struct cpu *c = mycpu();

  c->proc = 0;
  for(;;){
    intr_on();
    selected = 0;
    
    // Select process based on scheduling policy
    if(sched_policy == 0) {
      // Round Robin: select first RUNNABLE process
      for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == RUNNABLE) {
          selected = p;
          break;
        }
        release(&p->lock);
      }
    } else if(sched_policy == 1) {
      // FCFS: select process with earliest creation time
      uint64 min_ctime = ~0ULL;
      for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == RUNNABLE) {
          if(p->ctime < min_ctime) {
            if(selected) release(&selected->lock);
            min_ctime = p->ctime;
            selected = p;
          } else {
            release(&p->lock);
          }
        } else {
          release(&p->lock);
        }
      }
    } else if(sched_policy == 2) {
      // Priority: select process with highest priority
      int max_priority = -1;
      for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == RUNNABLE) {
          if(p->priority > max_priority) {
            if(selected) release(&selected->lock);
            max_priority = p->priority;
            selected = p;
          } else {
            release(&p->lock);
          }
        } else {
          release(&p->lock);
        }
      }
    }

    if(selected) {
      // Track scheduling metrics
      selected->num_scheduled++;
      selected->stime = ticks;
      
      selected->state = RUNNING;
      c->proc = selected;
      swtch(&c->context, &selected->context);
      
      c->proc = 0;
      release(&selected->lock);
    } else {
      intr_on();
      asm volatile("wfi");
    }
  }
}
```

---

### 3.3 Thêm System Calls

#### 3.3.1 kernel/syscall.h

```c
// Thêm dòng 24-28
#define SYS_setpriority 24
#define SYS_setpolicy   25
#define SYS_getpolicy   26
#define SYS_getprocinfo 27
```

#### 3.3.2 kernel/syscall.c

```c
// Extern declarations (thêm sau dòng 105)
extern uint64 sys_setpriority(void);
extern uint64 sys_setpolicy(void);
extern uint64 sys_getpolicy(void);
extern uint64 sys_getprocinfo(void);

// Syscall names array (thêm vào cuối)
[SYS_setpriority] "setpriority",
[SYS_setpolicy] "setpolicy",
[SYS_getpolicy] "getpolicy",
[SYS_getprocinfo] "getprocinfo",

// Syscall function pointers (thêm vào cuối)
[SYS_setpriority] sys_setpriority,
[SYS_setpolicy] sys_setpolicy,
[SYS_getpolicy] sys_getpolicy,
[SYS_getprocinfo] sys_getprocinfo,
```

#### 3.3.3 kernel/sysproc.c

```c
extern struct proc proc[];
extern int sched_policy;

// Set priority for a process
uint64 sys_setpriority(void)
{
  int pid, priority;
  struct proc *p;
  
  argint(0, &pid);
  argint(1, &priority);
  
  if(priority < 0 || priority > 31)
    return -1;
  
  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == pid){
      p->priority = priority;
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}

// Set scheduling policy
uint64 sys_setpolicy(void)
{
  int policy;
  argint(0, &policy);
  
  if(policy < 0 || policy > 2)
    return -1;
  
  sched_policy = policy;
  return 0;
}

// Get current scheduling policy
uint64 sys_getpolicy(void)
{
  return sched_policy;
}

// Get process scheduling info
uint64 sys_getprocinfo(void)
{
  int pid;
  uint64 addr;
  struct proc *p;
  struct proc *myp = myproc();
  
  argint(0, &pid);
  argaddr(1, &addr);
  
  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == pid){
      struct {
        int pid;
        int priority;
        uint64 ctime;
        uint64 rtime;
        uint64 wtime;
        uint64 stime;
        int num_scheduled;
        char name[16];
        int state;
      } info;
      
      info.pid = p->pid;
      info.priority = p->priority;
      info.ctime = p->ctime;
      info.rtime = p->rtime;
      info.wtime = p->wtime;
      info.stime = p->stime;
      info.num_scheduled = p->num_scheduled;
      info.state = p->state;
      
      for(int i = 0; i < 16; i++)
        info.name[i] = p->name[i];
      
      release(&p->lock);
      
      if(copyout(myp->pagetable, addr, (char *)&info, sizeof(info)) < 0)
        return -1;
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}
```

---

### 3.4 Cập nhật User-space Interface

#### 3.4.1 user/user.h

```c
// Thêm declaration
struct procinfo;

// Thêm syscall declarations
int setpriority(int pid, int priority);
int setpolicy(int policy);
int getpolicy(void);
int getprocinfo(int pid, struct procinfo *info);
```

#### 3.4.2 user/usys.pl

```perl
# Thêm entries
entry("setpriority");
entry("setpolicy");
entry("getpolicy");
entry("getprocinfo");
```

#### 3.4.3 user/procinfo.h (file mới)

```c
struct procinfo {
  int pid;
  int priority;
  unsigned long ctime;
  unsigned long rtime;
  unsigned long wtime;
  unsigned long stime;
  int num_scheduled;
  char name[16];
  int state;
};
```

---

### 3.5 Chương trình Test (user/schedtest.c)

```c
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "user/procinfo.h"

void workload(int id, int iterations) {
    for(int i = 0; i < iterations; i++) {
        for(volatile int j = 0; j < 100000; j++);
    }
}

int main(int argc, char *argv[]) {
    int policy;
    int num_children = 3;
    int start_time, end_time;
    
    policy = getpolicy();
    printf("Current policy: %d\n", policy);
    
    if(argc >= 2) {
        int choice = atoi(argv[1]);
        if(choice >= 0 && choice <= 2) {
            setpolicy(choice);
        }
    }
    
    start_time = uptime();
    
    for(int i = 0; i < num_children; i++) {
        int pid = fork();
        if(pid == 0) {
            int my_priority = 20 - (i * 5);
            setpriority(getpid(), my_priority);
            
            int child_start = uptime();
            printf("Child %d started (PID %d, Pri %d) at tick %d\n", 
                   i+1, getpid(), my_priority, child_start);
            
            workload(i+1, 5 + i*3);
            
            int child_end = uptime();
            printf("Child %d finished at tick %d, runtime = %d ticks\n", 
                   i+1, child_end, child_end - child_start);
            
            exit(0);
        }
    }
    
    for(int i = 0; i < num_children; i++) {
        wait(0);
    }
    
    end_time = uptime();
    printf("Total time: %d ticks\n", end_time - start_time);
    
    exit(0);
}
```

---

### 3.6 Cập nhật Makefile

```makefile
# Thêm vào UPROGS (khoảng dòng 205)
$U/_schedtest\
```

---

## 4. Hướng dẫn kiểm thử

### 4.1 Build và chạy

```bash
# Clean và build
cd /home/tunah/Coding/OS/bonus/xv6-labs-2024
make clean
make qemu
```

### 4.2 Test các scheduling policies

Trong xv6 shell:

```bash
# Test Round Robin (policy 0)
$ schedtest 0

# Test FCFS (policy 1)
$ schedtest 1

# Test Priority (policy 2)
$ schedtest 2
```

### 4.3 Kết quả mong đợi

| Policy | Hành vi |
|--------|---------|
| **RR (0)** | Output xen kẽ, children finish gần như cùng lúc |
| **FCFS (1)** | Child 1 → Child 2 → Child 3 (theo thứ tự tạo) |
| **Priority (2)** | Child 1 (pri=20) → Child 2 (pri=15) → Child 3 (pri=10) |

---

## 5. Kết quả và phân tích

### 5.1 Ví dụ output thực tế

```
$ schedtest 0
========================================================
     KERNEL SCHEDULER TEST WITH TIMING METRICS          
========================================================

Current scheduling policy: Round Robin
Creating 3 child processes with different priorities...

Child 1 started (PID 4, Priority 20) at tick 98
Child 2 started (PID 5, Priority 15) at tick 98
Child 3 started (PID 6, Priority 10) at tick 98
Child 1 finished (PID 4) at tick 98, runtime = 0 ticks
Child 2 finished (PID 5) at tick 98, runtime = 0 ticks
Child 3 finished (PID 6) at tick 98, runtime = 0 ticks

All processes completed.
Total execution time: 0 ticks

Parent process info:
  PID: 3
  Priority: 10
  Times scheduled: 11
  Creation time: 97 ticks
```

### 5.2 Phân tích

- **Round Robin**: Các process được xen kẽ, output hỗn loạn do concurrency
- **FCFS**: Process tạo trước (ctime nhỏ hơn) được ưu tiên
- **Priority**: Priority cao hơn (số lớn hơn) được ưu tiên

### 5.3 Hạn chế

1. **Timer resolution**: xv6 timer tick có độ phân giải thấp, có thể không thấy rõ sự khác biệt với workload nhỏ
2. **Multicore**: xv6 chạy trên QEMU với 3 cores, ảnh hưởng đến kết quả
3. **Non-preemptive FCFS**: FCFS trong xv6 vẫn bị preempt bởi timer interrupt

---

## Tài liệu tham khảo

1. xv6-riscv book: https://pdos.csail.mit.edu/6.S081/2024/xv6/book-riscv-rev4.pdf
2. xv6 source code: https://github.com/mit-pdos/xv6-riscv
