*This project has been created as part of the 42 curriculum by hrakoto2.*

# Codexion 1.5

## Description

Codexion is a concurrency simulation written in C. A number of coders sit around a circular co-working table. Each coder repeatedly goes through three phases: compiling, debugging and refactoring. Compiling requires two USB dongles, one in each hand, and there is exactly one dongle between each pair of neighbouring coders.

The goal is to keep every coder alive. A coder burns out if they do not start compiling within `time_to_burnout` milliseconds of their last compile start (or of the beginning of the simulation). The simulation stops either when a coder burns out or when every coder has compiled at least `number_of_compiles_required` times.

The project exercises:

- Threads (`pthread_create` / `pthread_join`), one thread per coder, plus one monitor thread.
- Mutexes and condition variables to protect shared dongle state.
- Fair arbitration through two schedulers: `fifo` (arrival order) and `edf` (Earliest Deadline First).
- Dongle cooldowns after release.
- Precise burnout detection and serialized logging.
- A custom binary min-heap used as the priority queue for both schedulers.

## Instructions

### Requirements

- A POSIX system (Linux or macOS)
- A C compiler supporting `cc`, with `-pthread` support
- `make`

### Compilation

```bash
make          # builds the `codexion` executable
make clean    # removes object files
make fclean   # removes object files and the executable
make re       # full rebuild
```

The project is compiled with `-Wall -Wextra -Werror -pthread`.

### Execution

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning |
|---|---|
| `number_of_coders` | Number of coders (and dongles). Must be ≥ 1. |
| `time_to_burnout` | Maximum time (ms) since the last compile start before a coder burns out. |
| `time_to_compile` | Duration (ms) of a compile. The coder holds two dongles during this time. |
| `time_to_debug` | Duration (ms) of a debugging phase. |
| `time_to_refactor` | Duration (ms) of a refactoring phase. |
| `number_of_compiles_required` | Each coder must compile at least this many times for the simulation to end successfully. |
| `dongle_cooldown` | Time (ms) a dongle stays unavailable after being released. |
| `scheduler` | `fifo` or `edf`. Any other value is rejected. |

All arguments are mandatory. Negative numbers, non-integers, a wrong argument count, and invalid scheduler names are rejected with an error message and a non-zero exit status.

### Examples

```bash
./codexion 4 800 200 200 200 7 100 fifo
./codexion 5 800 200 200 200 7 100 edf
```

### Output format

```
timestamp_in_ms X has taken a dongle
timestamp_in_ms X is compiling
timestamp_in_ms X is debugging
timestamp_in_ms X is refactoring
timestamp_in_ms X burned out
```

### Testing

Run the simulation with different schedulers and parameters, for example with a single coder (who must burn out, since there is only one dongle), with an even number of coders, and with an odd number of coders. Check that no two log lines are interleaved and that burnout messages appear within 10 ms of the actual deadline.

## Blocking cases handled

**Deadlock prevention.** A coder must hold two dongles to compile. Deadlock could occur if every coder grabbed their left dongle and waited for the right one. This is avoided by breaking the circular-wait condition: dongles are always acquired in a global order (lower index first). Hold-and-wait is limited because a coder only holds a dongle while it is waiting for the second one, and this wait is bounded by the burnout monitor.

**Coffman's conditions.**
- *Mutual exclusion*: inherent to a dongle, handled by its mutex.
- *Hold and wait*: a coder acquires both dongles atomically from the perspective of the scheduler. A dongle is only granted when it is free, and the coder then waits on the second one.
- *No preemption*: the monitor thread does not take dongles; it only signals the end of the simulation.
- *Circular wait*: broken by the ordered acquisition described above.

**Starvation prevention.**
- With `fifo`, requests are served in arrival order, so no request is overtaken indefinitely.
- With `edf`, the request with the earliest deadline (`last_compile_start + time_to_burnout`) is served first. A coder who has not compiled recently has an early deadline and is therefore prioritised.
- Ties in EDF deadlines are broken deterministically by coder number, so scheduling is fully reproducible.

**Cooldown handling.** Each dongle stores a `available_at` timestamp set to `release_time + dongle_cooldown`. A waiting coder uses `pthread_cond_timedwait` with that deadline, so cooldowns do not require busy-waiting and the coder wakes up as soon as the dongle becomes usable.

**Precise burnout detection.** A dedicated monitor thread loops over all coders, computes each coder's deadline, and sleeps until the nearest one. When a deadline passes, the monitor logs the burnout and sets the stop flag. Sleeping is done with a timed condition wait, so the monitor reacts within the required 10 ms tolerance and does not spin.

**Log serialization.** All output goes through a single `print_state()` function protected by a dedicated mutex. Each line is written completely while the lock is held, so two messages never interleave. The burnout message is checked under the same lock, which prevents a coder's state message from appearing after its burnout.

**Clean shutdown.** When the stop flag is set, all waiting threads are woken with `pthread_cond_broadcast`. Every coder checks the flag before each state change and exits cleanly. `pthread_join` is called on every thread, and all mutexes, condition variables and heap memory are destroyed and freed before exit.

## Thread synchronization mechanisms

**`pthread_mutex_t`**
- One mutex per dongle protects its state (`in_use`, `available_at`, and the waiting heap reference).
- One global mutex protects the simulation state (stop flag, count of completed compiles per coder).
- One mutex serializes all log output.

Example: when a coder wants a dongle, the mutex is locked, the state is checked, and the request is pushed into the dongle's heap. Without the lock, two coders could both see the dongle as free and both take it.

**`pthread_cond_t`**
- Each dongle has a condition variable. A coder waiting for a dongle sleeps on it with `pthread_cond_timedwait`, which handles both "dongle is busy" and "dongle is in cooldown" in a single wait.
- When a dongle is released, `pthread_cond_signal` wakes the waiter at the top of the heap, and the scheduler decides who that is.
- A global condition variable is used with `pthread_cond_broadcast` to wake everyone when the simulation stops.

**Custom priority queue (binary min-heap).** Each dongle owns a heap of pending requests. The key is either the arrival sequence number (`fifo`) or the `(deadline, coder_id)` pair (`edf`). Because the heap is only accessed under the dongle's mutex, no additional synchronisation is required for it.

**Monitor state.** The monitor reads each coder's `last_compile_start` under the coder's mutex, which prevents it from reading a torn or stale value while the coder updates it.

**Race conditions prevented.**
- *Double dongle grant*: prevented by checking and setting `in_use` under the dongle mutex.
- *Lost wake-up*: prevented by always re-checking the condition in a `while` loop around each wait.
- *Stale deadline*: the coder updates `last_compile_start` under its own lock before pushing the request, so the monitor always sees a consistent deadline.

**Thread-safe communication.** Coders never communicate directly. They only share the dongles, the global stop flag and the log. The monitor learns about each coder's progress through the coder's protected `last_compile_start` value.

## Resources

- [POSIX Threads Programming (LLNL)](https://hpc-tutorials.llnl.gov/posix/)
- [pthread_cond_timedwait(3) man page](https://man7.org/linux/man-pages/man3/pthread_cond_timedwait.3.html)
- [pthread_mutex_lock(3) man page](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3.html)
- [gettimeofday(2) man page](https://man7.org/linux/man-pages/man2/gettimeofday.2.html)
- [Coffman conditions (Wikipedia)](https://en.wikipedia.org/wiki/Deadlock#Necessary_conditions)
- [Dining philosophers problem (Wikipedia)](https://en.wikipedia.org/wiki/Dining_philosophers_problem)
- [Binary heap (Wikipedia)](https://en.wikipedia.org/wiki/Binary_heap)
- [Earliest deadline first scheduling (Wikipedia)](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)

### Use of AI

AI was used for the following tasks:
- Explaining the concepts of Coffman's conditions and the dining philosophers problem, then checking the explanations against the POSIX man pages.
- Reviewing the heap implementation for off-by-one errors in the sift-up and sift-down routines. Each suggestion was tested and understood before being kept.
- Drafting parts of this README, which were then rewritten and checked against the actual code.

AI was not used to generate the core scheduling logic, the monitor thread or the synchronization code. All of these were written and reviewed by the author, who can explain every line during evaluation.