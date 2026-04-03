#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "ringbuf.h"

static struct ringbuf g_ring;
static int g_ring_inited;

// Single-producer single-consumer ring; indices only touched by one side each.

void
ringbuf_init(struct ringbuf *rb)
{
  memset(rb, 0, sizeof(*rb));
  __atomic_store_n(&rb->write_idx, 0, __ATOMIC_RELAXED);
  __atomic_store_n(&rb->read_idx, 0, __ATOMIC_RELAXED);
}

int
ringbuf_enqueue(struct ringbuf *rb, struct ringbuf_msg *msg)
{
  uint32 w = __atomic_load_n(&rb->write_idx, __ATOMIC_RELAXED);
  uint32 r = __atomic_load_n(&rb->read_idx, __ATOMIC_ACQUIRE);

  if(w - r >= RINGBUF_SIZE)
    return -1;

  memmove(&rb->msgs[w & RINGBUF_MASK], msg, sizeof(*msg));
  __atomic_thread_fence(__ATOMIC_RELEASE);
  __atomic_store_n(&rb->write_idx, w + 1, __ATOMIC_RELEASE);
  return 0;
}

int
ringbuf_dequeue(struct ringbuf *rb, struct ringbuf_msg *msg)
{
  uint32 r = __atomic_load_n(&rb->read_idx, __ATOMIC_RELAXED);
  uint32 w = __atomic_load_n(&rb->write_idx, __ATOMIC_ACQUIRE);

  if(w == r)
    return -1;

  memmove(msg, &rb->msgs[r & RINGBUF_MASK], sizeof(*msg));
  __atomic_thread_fence(__ATOMIC_RELEASE);
  __atomic_store_n(&rb->read_idx, r + 1, __ATOMIC_RELEASE);
  return 0;
}

void
ringbuf_ipc_init(void)
{
  if(!g_ring_inited){
    ringbuf_init(&g_ring);
    g_ring_inited = 1;
  }
}

int
ringbuf_global_enqueue(struct ringbuf_msg *msg)
{
  return ringbuf_enqueue(&g_ring, msg);
}

int
ringbuf_global_dequeue(struct ringbuf_msg *msg)
{
  return ringbuf_dequeue(&g_ring, msg);
}
