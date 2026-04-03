#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  struct pstat st;
  int pid = getpid();

  if(procinfo(pid, &st) < 0){
    fprintf(2, "procinfo failed\n");
    exit(1);
  }

  printf("self: pid=%d name=%s state=%d sz=%u cpu_ticks=%u prio=%d q=%d ctx=%d ppid=%u\n",
         st.pid, st.name, st.state, st.sz, st.cpu_ticks,
         st.priority, st.queue_level, st.num_context_switches, st.parent_pid);

  int c = fork();
  if(c < 0){
    fprintf(2, "fork failed\n");
    exit(1);
  }
  if(c == 0){
    if(procinfo(getpid(), &st) < 0){
      fprintf(2, "child procinfo failed\n");
      exit(1);
    }
    printf("child: pid=%d ppid=%u\n", st.pid, st.parent_pid);
    exit(0);
  }
  wait(0);
  if(procinfo(c, &st) < 0){
    printf("procinfo(child pid) after wait: not found (expected)\n");
  } else {
    printf("unexpected: zombie still visible as pid %d\n", c);
  }

  exit(0);
}
