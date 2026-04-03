#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  struct ringbuf_msg m;
  int c = fork();

  if(c < 0){
    fprintf(2, "fork failed\n");
    exit(1);
  }

  if(c == 0){
    /* consumer */
    for(int i = 0; i < 3; i++){
      while(ringbuf_recv(&m) < 0)
        pause(1);
      printf("recv: len=%u word0=%llx\n", m.len, m.data[0]);
    }
    exit(0);
  }

  /* producer */
  for(int i = 0; i < 3; i++){
    memset(&m, 0, sizeof(m));
    m.len = 4;
    m.data[0] = 0x100 + i;
    while(ringbuf_send(&m) < 0)
      pause(1);
  }

  wait(0);
  printf("ringbuf_test done\n");
  exit(0);
}
