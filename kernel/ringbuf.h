#include "types.h"

#define RINGBUF_SIZE 256
#define RINGBUF_MASK (RINGBUF_SIZE - 1)

struct ringbuf_msg {
  uint64 data[64];
  uint32 len;
};

struct ringbuf {
  struct ringbuf_msg msgs[RINGBUF_SIZE];
  uint32 write_idx;
  uint32 read_idx;
};

void ringbuf_init(struct ringbuf *rb);
int ringbuf_enqueue(struct ringbuf *rb, struct ringbuf_msg *msg);
int ringbuf_dequeue(struct ringbuf *rb, struct ringbuf_msg *msg);

void ringbuf_ipc_init(void);
int ringbuf_global_enqueue(struct ringbuf_msg *msg);
int ringbuf_global_dequeue(struct ringbuf_msg *msg);
