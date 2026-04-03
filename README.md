# xv6-riscv kernel extensions

This repository is [MIT xv6-riscv](https://github.com/mit-pdos/xv6-riscv) with three teaching-oriented kernel extensions: **process introspection**, **lock-free IPC**, and a **multi-level feedback queue (MLFQ) scheduler**. The upstream `README` file still describes the original xv6 project and acknowledgments.

---

## What we built

### 1. `procinfo` system call (`SYS_procinfo`)

A new syscall copies a **`struct pstat`** into user space for a given PID: name, state, memory size, CPU tick count, scheduler priority/queue level, context-switch count, and parent PID. User programs call `procinfo(pid, &st)`; the kernel walks the process table under per-process locks and validates the user buffer before `copyout`.

**Why it matters:** Real OSes expose similar data through `/proc` (Linux) or `sysctl` (BSD). In a tiny kernel, implementing this end-to-end forces you to understand syscall dispatch (RISC-V `ecall`, arguments in `a0`–`a7`, return in `a0`), the trap path, and how kernel structures map to a stable user-visible layout.

### 2. Lock-free ring buffer + `ringbuf_send` / `ringbuf_recv`

The kernel implements a **single-producer, single-consumer (SPSC)** ring buffer using **atomic indices** and acquire/release ordering (`__atomic_*`), not a spinlock around the buffer. A global ring is shared across processes; user code passes messages via syscalls that `copyin` / `copyout` a fixed **`struct ringbuf_msg`** (payload + length).

**Why it matters:** Many high-throughput systems use lock-free queues between threads or cores to cut contention. Here you see the core idea: each side owns one index, and memory order makes data visible before index updates. The syscalls add copying (not true zero-copy between user address spaces), but the **ring itself** is the same pattern used in production kernels and runtimes.

### 3. MLFQ scheduler

Scheduling was extended from simple round-robin to **four priority levels** (`queue_level` 0 = highest). The scheduler picks the runnable process with the **smallest** `queue_level`. Time slices grow with level (`1 << queue_level` timer ticks). On slice expiry, the running process may be **demoted** to a lower queue and **yields**. A global **aging** pass (every `MLFQ_AGING_THRESHOLD` ticks on the boot CPU) resets non-unused processes to queue 0 to limit starvation.

**Why it matters:** Interactive workloads benefit from short slices at high priority; CPU-bound work drifts down. Starvation avoidance via aging is a standard theme in OS courses and in real schedulers (CFS, Windows, etc., use different mechanisms but the same goals). You must integrate policy with **existing xv6 locking**: only `p->lock` around `state` changes and `swtch`, and timer handling in `trap.c`.

---

## What we learned

- **End-to-end system calls:** Plumb a number in `syscall.h`, register the handler, implement validation and kernel work, expose `user.h` + `usys.pl`, and reason about the full path from user code to kernel and back.

- **Kernel vs user contracts:** Duplicated `struct pstat` (and message layout) on both sides only works if layouts stay identical; wrong sizes or padding assumptions break silently.

- **Concurrency without one big lock:** The ring buffer shows how **atomics and fences** express ordering; the rest of the kernel still uses spinlocks where sharing is broader than strict SPSC.

- **Scheduling is policy + mechanism:** MLFQ is “policy” (who runs, for how long); the mechanism is still xv6’s `scheduler` / `sched` / `swtch` / timer interrupts. Demotion and aging have to cooperate with **per-CPU timer interrupts** and voluntary `yield`.

- **Observability aids debugging:** `procinfo` is a minimal analogue of production introspection tools—useful for verifying scheduler state and CPU time without a full tracer.

---

## How to build and try it

Requires a RISC-V cross toolchain (e.g. `riscv64-elf-gcc`) and `qemu-system-riscv64`.

```sh
make qemu
```

In the shell:

- `procinfo_test` — prints stats for self, child, and a reaped PID.
- `ringbuf_test` — parent sends, child receives over the global ring (with retry when empty/full).

---

## Files touched (high level)

| Area | Files |
|------|--------|
| Syscalls | `kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c` |
| Processes / MLFQ | `kernel/proc.h`, `kernel/proc.c`, `kernel/trap.c` |
| Ring buffer | `kernel/ringbuf.h`, `kernel/ringbuf.c`, `kernel/defs.h` |
| User API | `user/user.h`, `user/usys.pl` |
| Tests | `user/procinfo_test.c`, `user/ringbuf_test.c` |
| Build | `Makefile` (`ringbuf.o`, new `UPROGS`) |

This README describes **this fork’s** changes; the original xv6 license and credits remain in `LICENSE` and `README`.
