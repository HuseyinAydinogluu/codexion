*This project has been created as part of the 42 curriculum by haydinog.*

# Codexion

## Description

**Codexion** is a multithreaded C concurrency simulation built around a circular table of coders who share USB dongles to compile, debug, and refactor code. Each coder runs in its own POSIX thread and needs two adjacent dongles to compile. A separate monitor thread tracks every coder's compile deadline and completion count so the simulation stops accurately on either a burnout or when all coders reach the required number of compiles.

To arbitrate access to each dongle fairly without using standard priority-queue libraries or global variables, every dongle maintains its own custom **binary min-heap** supporting two scheduling policies:

- **`fifo`** — First-In, First-Out based on a monotonically increasing request ticket (`seq`).
- **`edf`** — Earliest Deadline First based on `last_compile_start + time_to_burnout`, with deterministic tie-breaking (`deadline` → `seq` → `coder_id`).

### Project Structure

| File | Responsibility |
| --- | --- |
| `header/codexion.h` | Shared types, enums (`CODEX_FIFO`, `CODEX_EDF`, `t_state`), structs, and prototypes |
| `src/main.c` | Argument parsing, initialization, synchronized thread startup, join lifecycle, and cleanup |
| `src/parser.c` | Strict CLI validation with overflow checks and scheduler matching |
| `src/time.c` | `CLOCK_MONOTONIC` millisecond clock, `CLOCK_REALTIME` `timespec` conversion, and interruptible `precise_sleep` |
| `src/heap_utils.c` | Request priority comparator (`req_is_higher`) and swap helper |
| `src/heap.c` | Custom binary min-heap (`heap_init`, `heap_destroy`, `heap_peek`, `heap_push`, `heap_pop`) |
| `src/init.c` | Allocation and initialization/destruction of dongles, coders, heaps, mutexes, and condvars |
| `src/log.c` | Thread-safe stop flag helpers and serialized state logging |
| `src/dongle.c` | Atomic pair queue reservation (`dongle_acquire_pair`), cooldown release (`dongle_release_pair`), and shutdown wakeup (`wake_all_dongles`) |
| `src/coder.c` | Coder lifecycle (`wait_start`, `if_single_coder`, `do_compile`, `coder_routine`) |
| `src/monitoring.c` | Dedicated monitor thread detecting burnouts and completion (`check_one_coder`, `check_coders`, `monitor_routine`) |
| `Makefile` | Build rules (`all`, `clean`, `fclean`, `re`) using `cc -Wall -Wextra -Werror -pthread -Iheader` |

## Instructions

### Compilation

Build the executable from the repository root:

```bash
make
```

Available `Makefile` targets:

- `make` / `make all` — compiles object files and links `codexion` without unnecessary relinking.
- `make clean` — removes `.o` object files.
- `make fclean` — removes object files and the `codexion` binary.
- `make re` — rebuilds the project from scratch.

### Usage

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Description | Valid Range |
| --- | --- | --- |
| `number_of_coders` | Number of coders and shared dongles | `1` to `INT_MAX` |
| `time_to_burnout` | Max time (ms) allowed since last compile start | `0` to `LONG_MAX` |
| `time_to_compile` | Duration (ms) spent compiling with two dongles | `0` to `LONG_MAX` |
| `time_to_debug` | Duration (ms) spent debugging after releasing dongles | `0` to `LONG_MAX` |
| `time_to_refactor` | Duration (ms) spent refactoring after debugging | `0` to `LONG_MAX` |
| `number_of_compiles_required` | Required compiles per coder to stop cleanly | `0` to `INT_MAX` |
| `dongle_cooldown` | Cooldown period (ms) before a released dongle can be reused | `0` to `LONG_MAX` |
| `scheduler` | Queue scheduling policy | exact `"fifo"` or `"edf"` |

Invalid inputs (wrong argument count, negative values, non-integer strings, integer overflow, or invalid scheduler names) are rejected with an error message on `stderr`.

### Example Runs

```bash
# Single coder (cannot acquire two dongles; burns out at ~800 ms)
./codexion 1 800 200 200 200 3 50 fifo

# Four coders under FIFO and EDF (complete cleanly without burnout)
./codexion 4 800 200 200 200 3 50 fifo
./codexion 4 800 200 200 200 3 50 edf

# Five coders (odd table size) under EDF
./codexion 5 800 200 200 200 3 50 edf

# Forced burnout check (stops promptly at ~300 ms)
./codexion 4 300 200 200 200 5 50 fifo
```

### Verification Commands

```bash
# 42 Norm compliance
norminette src/*.c header/*.h

# Data-race check with ThreadSanitizer (use setarch on newer Linux kernels if ASLR conflicts)
cc -Wall -Wextra -Werror -pthread -Iheader -fsanitize=thread src/*.c -o codexion_tsan
setarch $(uname -m) -R ./codexion_tsan 5 3000 200 200 200 10 400 fifo

# Memory error / leak check with AddressSanitizer
cc -Wall -Wextra -Werror -pthread -Iheader -fsanitize=address src/*.c -o codexion_asan
./codexion_asan 5 3000 200 200 200 10 400 edf
```

## Blocking Cases Handled

- **Deadlock & Hold-and-Wait Elimination (Coffman's Four Conditions):**  
  Deadlock requires all four Coffman conditions (*Mutual Exclusion*, *Hold and Wait*, *No Preemption*, and *Circular Wait*). Two protections are enforced simultaneously:
  1. During initialization (`src/init.c`), each coder is assigned `first` as the adjacent dongle with the **smaller ID** and `second` as the one with the **larger ID**, establishing a strict lock order (`sched_mutex` → `first->mutex` → `second->mutex`) that breaks **Circular Wait**.
  2. In `dongle_acquire_pair` (`src/dongle.c`), a coder enters both adjacent dongles' min-heaps with the same sequence ticket (`sim->next_seq++`) and claims both dongles atomically only when both are free, off cooldown, and the coder sits at the top of both heaps. Eliminating **Hold and Wait** prevents neighbor chain convoys under high cooldowns (such as `5 3000 200 200 200 10 400 fifo`).
- **Starvation Prevention and Liveness:**  
  Each dongle owns an independent binary min-heap queue. Under `fifo`, requests are served strictly in arrival order (`seq`). Under `edf`, requests are prioritized by earliest burnout deadline (`last_compile_start + time_to_burnout`) with deterministic tie-breaking (`deadline` → `seq` → `coder_id`). All coder threads synchronize on a startup barrier (`sim->ready`) so `sim->start_time` begins only after every thread is created, and non-independent neighbors apply a 1 ms initial stagger (`usleep(1000)`) so maximal non-adjacent pairs compile immediately at `0 ms`.
- **Dongle Cooldown Handling:**  
  When `dongle_release_pair` frees both dongles (`in_use = 0`), it sets `cooldown_until = get_time_ms() + sim->dongle_cooldown` under each dongle's mutex and broadcasts on `sim->sched_cond`. A coder at the top of both heaps uses `pthread_cond_timedwait` (`CLOCK_REALTIME`) until `max(first->cooldown_until, second->cooldown_until)`, avoiding busy-waiting while waking at the exact millisecond both dongles finish cooling down.
- **Precise Burnout Detection & Single-Coder Edge Case:**  
  The monitor thread scans every coder every `500 µs` (`usleep(500)`), keeping burnout reporting well within the 10 ms tolerance. When `number_of_coders == 1`, the coder locks and acquires its single dongle, logs `has taken a dongle`, and waits passively until the monitor detects burnout and signals shutdown.
- **Log Serialization:**  
  All output lines are serialized by `sim->log_mutex` so timestamps and messages never interleave. When a burnout is detected, `set_stopped(sim)` is called before `log_state(coder, STATE_BURNOUT)` so no further non-burnout messages can print afterward.

## Thread Synchronization Mechanisms

### Mutexes (`pthread_mutex_t`)

Every piece of shared mutable state has a dedicated mutex, with zero global variables:

- **`dongle->mutex`** (one per dongle) — protects each dongle's `in_use`, `cooldown_until`, and `queue`, always locked in ascending dongle ID order (`first->mutex` → `second->mutex`).
- **`sim->sched_mutex`** — coordinates atomic two-dongle queue insertion, pair readiness checks, startup barrier (`sim->ready`), and `sim->next_seq`.
- **`coder->state_mutex`** (one per coder) — protects `last_compile_start` and `compile_count`, which are written by the coder thread and read by the monitor thread.
- **`sim->stop_mutex`** — protects the shared `sim->stop` termination flag.
- **`sim->log_mutex`** — serializes `printf` calls so each log line is printed atomically.

### Condition Variables (`pthread_cond_t`)

`sim->sched_cond` is paired with `sim->sched_mutex`:

- **`pthread_cond_wait`** puts waiting coders to sleep during startup synchronization or when either adjacent dongle is in use / another request holds higher priority in either heap, atomically releasing `sim->sched_mutex` and re-acquiring it on wakeup.
- **`pthread_cond_timedwait`** sleeps specifically until the later of the two dongles' `cooldown_until` timestamps when the coder is already at the top of both heaps and both dongles are free.
- **Spurious wakeup safety:** All wait checks run inside a `while (!is_stopped(sim))` loop that re-evaluates `in_use`, heap roots (`heap_peek`), and `cooldown_until` under `first->mutex` and `second->mutex` on every wakeup.
- **`pthread_cond_broadcast`** is used on `dongle_release_pair`, startup release, and `wake_all_dongles` so that newly eligible non-adjacent coder pairs (and all waiting threads during shutdown) wake up immediately.

### Race Condition Prevention & Coder–Monitor Communication

- **Strict lock hierarchy:** Locks follow a strict directed acyclic order (`sched_mutex` → `first->mutex` → `second->mutex`, `sched_mutex` → `stop_mutex`, and `log_mutex` → `stop_mutex`), while `coder->state_mutex` and `stop_mutex` act purely as leaf locks, making AB-BA deadlocks impossible.
- **No locks held across sleep or I/O:** `coder->state_mutex` and `dongle->mutex` are locked only for O(log N) heap/state updates and released before calling `log_state`, `precise_sleep`, or `pthread_cond_wait`.
- **Clean shutdown:** When the monitor detects either a burnout or completion of `number_of_compiles_required` across all coders, it calls `set_stopped(sim)` followed by `wake_all_dongles(sim)`. `main` joins the monitor and all coder threads before calling `sim_destroy`, ensuring no mutex or condition variable is destroyed while still in use.

## Resources

### Technical References

- Linux `man` pages: `man 7 pthreads`, `man 3 pthread_create`, `man 3 pthread_join`, `man 3 pthread_mutex_lock`, `man 3 pthread_cond_wait`, `man 3 pthread_cond_timedwait`, `man 3 clock_gettime`
- POSIX Threads Programming (Lawrence Livermore National Laboratory)
- Coffman's Deadlock Conditions & lock-ordering strategies for resource allocation graphs
- Binary Min-Heap array indexing (`parent = (i - 1) / 2`, `left = 2 * i + 1`, `right = 2 * i + 2`)
- ThreadSanitizer & AddressSanitizer documentation (LLVM / GCC)

### AI Usage

AI assistance was used for planning, explaining concurrency concepts, reviewing and debugging code, and drafting this README.

