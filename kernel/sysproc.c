#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "sysinfo.h"

extern struct proc proc[];

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// set the trace mask for the current process
uint64
sys_trace(void)
{
  int mask;
  
  argint(0, &mask);
  myproc()->trace_mask = mask;
  return 0;
}

uint64
sys_sysinfo(void)
{
  uint64 addr;
  struct sysinfo info;
  struct proc *p = myproc();

  argaddr(0, &addr);

  info.freemem = freemem();
  info.nproc = nproc();

  if(copyout(p->pagetable, addr, (char *)&info, sizeof(info)) < 0)
    return -1;
  return 0;
}

// Set priority for a process
uint64
sys_setpriority(void)
{
  int pid, priority;
  struct proc *p;
  
  argint(0, &pid);
  argint(1, &priority);
  
  if(priority < 0 || priority > 31)
    return -1;
  
  // Find process and set priority
  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == pid){
      p->priority = priority;
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;  // Process not found
}

// Set scheduling policy (0=RR, 1=FCFS, 2=Priority)
extern int sched_policy;

uint64
sys_setpolicy(void)
{
  int policy;
  argint(0, &policy);
  
  if(policy < 0 || policy > 2)
    return -1;
  
  sched_policy = policy;
  return 0;
}

// Get current scheduling policy
uint64
sys_getpolicy(void)
{
  return sched_policy;
}

// Get process scheduling info
uint64
sys_getprocinfo(void)
{
  int pid;
  uint64 addr;
  struct proc *p;
  struct proc *myp = myproc();
  
  argint(0, &pid);
  argaddr(1, &addr);
  
  // Find process by PID
  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == pid){
      // Create info struct on stack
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
      
      // Copy name
      for(int i = 0; i < 16; i++)
        info.name[i] = p->name[i];
      
      release(&p->lock);
      
      // Copy to user space
      if(copyout(myp->pagetable, addr, (char *)&info, sizeof(info)) < 0)
        return -1;
      return 0;
    }
    release(&p->lock);
  }
  return -1;  // Process not found
}
