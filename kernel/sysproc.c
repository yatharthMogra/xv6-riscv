#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "ringbuf.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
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
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    if(addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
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
  return kkill(pid);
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

uint64
sys_procinfo(void)
{
  int pid;
  uint64 addr;
  struct proc *p;
  struct pstat st;
  struct proc *cur = myproc();

  argint(0, &pid);
  argaddr(1, &addr);
  if(addr >= cur->sz || addr + sizeof(st) > cur->sz)
    return -1;

  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == pid){
      st.pid = p->pid;
      safestrcpy(st.name, p->name, sizeof(st.name));
      st.state = p->state;
      st.sz = (uint)p->sz;
      st.cpu_ticks = p->cpu_ticks;
      st.priority = p->priority;
      st.queue_level = p->queue_level;
      st.num_context_switches = p->context_switches;
      st.parent_pid = (p->parent ? p->parent->pid : 0);
      release(&p->lock);
      if(copyout(cur->pagetable, addr, (char*)&st, sizeof(st)) < 0)
        return -1;
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}

uint64
sys_ringbuf_send(void)
{
  uint64 addr;
  struct ringbuf_msg msg;
  struct proc *p = myproc();

  argaddr(0, &addr);
  if(addr >= p->sz || addr + sizeof(msg) > p->sz)
    return -1;
  if(copyin(p->pagetable, (char*)&msg, addr, sizeof(msg)) < 0)
    return -1;
  if(ringbuf_global_enqueue(&msg) < 0)
    return -1;
  return 0;
}

uint64
sys_ringbuf_recv(void)
{
  uint64 addr;
  struct ringbuf_msg msg;
  struct proc *p = myproc();

  argaddr(0, &addr);
  if(addr >= p->sz || addr + sizeof(msg) > p->sz)
    return -1;
  if(ringbuf_global_dequeue(&msg) < 0)
    return -1;
  if(copyout(p->pagetable, addr, (char*)&msg, sizeof(msg)) < 0)
    return -1;
  return 0;
}
