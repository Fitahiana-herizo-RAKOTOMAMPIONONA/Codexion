*This project has been created as part of the 42 curriculum by hrakoto2.*

# Codexion (Version 1.5)

## Description

**Codexion** is a high-performance concurrency and synchronization simulation written in C. It models an inclusive circular co-working space where multiple programmers ("coders") compete for shared, scarce hardware resources—specialized USB dongles—to compile quantum code on a central Quantum Compiler.

Each coder continually cycles through three distinct, mutually exclusive phases:
1. **Compiling**: Requires holding two USB dongles simultaneously (one on the coder's left, one on their right).
2. **Debugging**: Begins immediately after releasing both dongles onto the table.
3. **Refactoring**: Begins after debugging. Upon completing refactoring, the coder immediately requests dongles to compile again.

### Key Simulation Rules
- **Dongle Scarcity**: There is exactly one dongle between each neighboring pair of coders. If there are $N$ coders, there are $N$ dongles on the table. If there is only $1$ coder, there is only $1$ dongle on the table.
- **Quantum Compilation Requirement**: Compiling strictly requires **two dongles** plugged in simultaneously (one in each hand).
- **Dongle Cooldown**: Once released, a dongle enters a mandatory cooldown period (`dongle_cooldown` ms) during which it cannot be taken by any coder.
- **Arbitration Policy**: When multiple coders request dongles, access is arbitrated fairly by a custom priority queue:
  - **FIFO** (*First In, First Out*): Requests are served in arrival order.
  - **EDF** (*Earliest Deadline First*): Requests are served according to earliest deadline: $\text{deadline} = \text{last\_compile\_start} + \text{time\_to\_burnout}$.
- **Burnout**: If a coder fails to start compiling within `time_to_burnout` ms since their last compile start (or since simulation start), they burn out.
- **Termination**: The simulation terminates immediately when a coder burns out or when all coders have completed at least `number_of_compiles_required` compilations.

---

## Instructions

### Requirements
- POSIX-compliant operating system (Linux or macOS)
- A C compiler (`cc` or `gcc`) supporting `-Wall -Wextra -Werror -pthread`
- GNU `make`

### Compilation
The provided `Makefile` includes all mandatory targets without unnecessary relinking:

```bash
make          # Compiles the executable named `codexion`
make clean    # Removes intermediate object files (*.o)
make fclean   # Removes object files and the `codexion` executable
make re       # Rebuilds the entire project from scratch
```

### Execution
The program accepts exactly 8 mandatory command-line arguments:

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Type | Description |
|---|---|---|
| `number_of_coders` | Integer ($\ge 1$) | Number of coders sitting around the table (and number of dongles). |
| `time_to_burnout` | Milliseconds ($> 0$) | Max time since last compile start before a coder burns out. |
| `time_to_compile` | Milliseconds ($> 0$) | Duration spent compiling quantum code with two dongles held. |
| `time_to_debug` | Milliseconds ($> 0$) | Duration spent debugging after releasing dongles. |
| `time_to_refactor` | Milliseconds ($> 0$) | Duration spent refactoring before requesting dongles again. |
| `number_of_compiles_required` | Integer ($> 0$) | Number of times every coder must compile for a successful completion. |
| `dongle_cooldown` | Milliseconds ($\ge 0$) | Cooldown period before a released dongle can be acquired again. |
| `scheduler` | String | Arbitration policy: strictly `fifo` or `edf` (case-insensitive). |

### Examples

```bash
# 4 coders competing with FIFO scheduling and a 50 ms cooldown
./codexion 4 800 200 200 200 7 50 fifo

# 5 coders competing with EDF scheduling and an 80 ms cooldown
./codexion 5 3000 200 200 200 10 80 edf

# Edge case: single coder (must burn out at 800 ms since only 1 dongle is present)
./codexion 1 800 200 200 200 3 50 fifo
```

### Output Log Format
Every state change is printed to standard output in strict chronological order with serialized timestamping:

```
timestamp_in_ms X has taken a dongle
timestamp_in_ms X is compiling
timestamp_in_ms X is debugging
timestamp_in_ms X is refactoring
timestamp_in_ms X burned out
```
- `timestamp_in_ms` is the elapsed time in milliseconds since simulation start.
- `X` is the coder identifier ($1 \le X \le \text{number\_of\_coders}$).
- A burnout notification is displayed within **10 ms** of the actual occurrence.

---

## Technical Choices & Architectural Design

### 1. Dedicated Scheduler Thread Architecture
Rather than delegating dongle contention to ad-hoc decentralized locking across coder threads, Codexion employs a dedicated **Scheduler Thread** coordinating requests through a shared synchronized state:
- When a coder completes refactoring, it packages its request (`coder_id`, `request_time`, `deadline`) and submits it to the simulation queue via `submit_request()`.
- The scheduler thread arbitrates dongles based on the active policy (`fifo` or `edf`), atomically updates dongle statuses, and wakes granted coders via individual condition variables (`coder->cond`).
- This decouples the coders' lifecycle from arbitration complexity and guarantees strict global policy compliance.

### 2. Prevention of Head-of-Line (HoL) Blocking & Simultaneous Compilation
A major pitfall in priority-based resource allocation is *Head-of-Line (HoL) blocking*: if the request at the top of the queue is waiting for a busy or cooling dongle, a naive scheduler sleeps and blocks all subsequent requests—even those whose required dongles are completely free.

Our scheduler eliminates HoL blocking through **non-blocking opportunistic scanning**:
1. At each scheduling tick, `find_ready_request()` scans the priority queue and selects the highest-priority request whose left and right dongles are **both free and cooled down**.
2. When found, the coder is granted and extracted from the priority queue using `heap_remove_at()`.
3. The scheduler immediately loops without sleeping to evaluate if another independent pair of dongles can be granted.
4. As a result, **non-adjacent coders compile simultaneously in parallel** (e.g., Coders 1 & 3, or Coders 2 & 4). For $N$ coders, up to $\lfloor N / 2 \rfloor$ coders compile concurrently at all times, maximizing compiler throughput and preserving liveness.

### 3. Custom Binary Min-Heap Priority Queue
In compliance with the project specification (prohibiting standard library priority queues), a custom dynamic **binary min-heap** is implemented:
- **`heap_insert()`**: Appends the request and performs a sift-up (`heap_up()`) in $O(\log N)$.
- **`heap_extract()`**: Extracts the root in $O(\log N)$ by replacing index 0 with the last element and performing a sift-down (`heap_down()`).
- **`heap_remove_at()`**: Removes an arbitrary element at `index` in $O(\log N)$, sifting down and up as needed. This allows the scheduler to grant any ready candidate anywhere in the heap while preserving the min-heap invariant.
- **Dynamic Reallocation**: Automatically doubles capacity if request volume exceeds initial capacity.

### 4. Deterministic Multi-Level Tie-Breaking
Under real-time operating conditions, equal deadlines or identical arrival timestamps can occur. To satisfy the project requirement for fully deterministic scheduling:
- **FIFO**: Compares `request_time`. If equal, breaks ties deterministically using `coder_id`.
- **EDF**: Compares `deadline`. If deadlines are identical, breaks ties by `request_time` (favoring the coder that has waited longer), and finally by `coder_id`.

### 5. Interruptible Sleep Mechanism
Standard `usleep()` or non-interruptible delays can cause delayed shutdown and latency when another coder burns out or when the simulation goal is met.
All phase delays (`compile`, `debug`, `refactor`) use **`interruptible_sleep()`**, implemented with `pthread_cond_timedwait()` linked to `sim->sleep_cond` under `sim->state_mutex`. When the monitor detects a burnout or completion, it broadcasts `sleep_cond`, causing every coder thread to wake up immediately and terminate cleanly.

---

## Blocking Cases Handled

### Deadlock Prevention and Coffman's Conditions
Deadlock in the dining philosophers problem occurs when all four Coffman conditions hold simultaneously:

1. **Mutual Exclusion**: A USB dongle can only be held by one coder at a time. This condition is inherent to the physical dongle and protected by `sim->scheduler_mutex`.
2. **Hold and Wait**: *Eliminated entirely by design.* A coder never holds one dongle while waiting for another. Dongles are acquired **atomically** from the perspective of the coder: the scheduler grants both dongles together only when both are free and cooled down (`can_take_dongles`). If either dongle is unavailable, the coder holds neither.
3. **No Preemption**: Dongles cannot be forcibly confiscated from a coder while quantum compilation is actively running. They are voluntarily released upon compile completion.
4. **Circular Wait**: *Broken by atomic scheduling.* Because coders never enter a state of holding one dongle while waiting on an adjacent coder for a second dongle, circular dependency chains cannot form.

### Starvation Prevention & Liveness Guarantee
- **Under FIFO**: Requests are strictly queued in arrival order. Because compilation, debugging, and refactoring durations are finite, every coder's request advances forward, ensuring bounded waiting times.
- **Under EDF**: Every time a coder compiles, their next deadline shifts forward ($\text{last\_compile\_start} + \text{time\_to\_burnout}$). Coders who have not compiled recently retain earlier deadlines and are prioritized by the min-heap. Under feasible timing parameters, no coder starves or burns out.

### Dongle Cooldown Handling
Each dongle structure maintains an `available_at` timestamp:
$$\text{available\_at} = \text{current\_time} + \text{dongle\_cooldown}$$
When released, the dongle is marked unavailable for the duration of the cooldown. The scheduler calculates the minimum remaining cooldown across all waiting coders whose dongles are idle (`get_min_cooldown`) and performs a precision timed wait (`pthread_cond_timedwait`). This avoids CPU-intensive polling and ensures that coders are granted immediately when cooldown expires.

### Single Coder Edge Case (`number_of_coders == 1`)
The subject explicitly states:
> *"If there is only one coder, there should be only one dongle on the table."*
> *"Compiling quantum code requires two dongles plugged in simultaneously..."*

In this scenario:
- The lone coder takes the single available dongle (`0 1 has taken a dongle`).
- Because a second dongle does not exist on the table, the coder cannot compile and waits indefinitely.
- The monitor thread continuously tracks elapsed time and detects that the coder exceeded `time_to_burnout` without compiling.
- The monitor logs `X 1 burned out` within the required 10 ms tolerance and cleanly halts the simulation.

### Precise Burnout Detection
A dedicated **Monitor Thread** (`monitor_routine`) supervises the state of all coders:
- It safely reads each coder's `last_compile_start` under `state_mutex`.
- It evaluates $\text{current\_time} - \text{last\_compile\_start} \ge \text{time\_to\_burnout}$.
- Upon burnout, it immediately logs the burnout via `print_format()` and calls `set_simulation_stop()`, signaling all condition variables and halting the simulation within $\le 10$ ms.

### Log Serialization
Console logging is protected by a dedicated mutex (`sim->print_mutex`). Every log line is formatted and written atomically in a single critical section, guaranteeing that lines never interleave or corrupt each other.

---

## Thread Synchronization Mechanisms

### POSIX Threading Primitives Used

| Primitive | Variable | Scope & Responsibility |
|---|---|---|
| `pthread_mutex_t` | `sim->scheduler_mutex` | Protects the priority queue (`sim->heap`) and all dongles' status (`available`, `available_at`). |
| `pthread_mutex_t` | `sim->state_mutex` | Protects simulation control state (`sim->stop`, coders' `last_compile_start`, and `compile_count`). |
| `pthread_mutex_t` | `sim->print_mutex` | Serializes standard output, preventing message interleaving. |
| `pthread_mutex_t` | `coder->mutex` | Protects individual coder notification flags (`coder->granted`). |
| `pthread_cond_t` | `sim->scheduler_cond` | Signals the scheduler when a new request arrives, a dongle is released, or simulation stops. |
| `pthread_cond_t` | `sim->sleep_cond` | Enables interruptible timed sleep for coder delays (`compile`, `debug`, `refactor`). |
| `pthread_cond_t` | `coder->cond` | Point-to-point condition variable signaled by the scheduler when granting dongles to that coder. |

### Race Conditions Prevented

1. **Simultaneous Dongle Allocation**:
   Two threads could attempt to claim the same free dongle simultaneously. Prevented by locking `scheduler_mutex` during evaluation and status update (`coder->left->available = 1`, `coder->right->available = 1`).
2. **Torn Timestamp Reads**:
   Reading `coder->last_compile_start` while it is being updated by a coder thread could lead to corrupted 64-bit values on certain architectures. Prevented by locking `state_mutex` whenever `last_compile_start` is read or written.
3. **Lost Wakeup Signals**:
   A condition signal sent before a thread begins waiting can result in permanent blockage. Prevented by adhering to POSIX standard patterns: condition variables are always paired with explicit state predicates (`coder->granted`, `sim->stop`) enclosed within `while` loops.
4. **Post-Burnout Output**:
   Once a coder burns out, no subsequent state transitions should be logged. The monitor triggers `set_simulation_stop()` under lock, and coders evaluate `simulation_stopped()` before advancing state.

### Thread-Safe Communication Model
- **Coders to Scheduler**: Coders communicate need exclusively by inserting structured `t_request` tokens into `sim->heap` under `scheduler_mutex` and signaling `scheduler_cond`.
- **Scheduler to Coders**: The scheduler communicates grants by toggling `coder->granted = 1` and signaling the coder's private `coder->cond`.
- **Coders to Monitor**: Coders publish their progress by updating `last_compile_start` and `compile_count` under `state_mutex`. The monitor observes these variables passively without altering coder execution.

---

## Resources & AI Usage

### References
- [POSIX Threads Programming (Lawrence Livermore National Laboratory)](https://hpc-tutorials.llnl.gov/posix/)
- [pthread_cond_timedwait(3) — Linux Manual Page](https://man7.org/linux/man-pages/man3/pthread_cond_timedwait.3.html)
- [pthread_mutex_lock(3) — Linux Manual Page](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3.html)
- [Dining Philosophers Problem & Concurrency Patterns (Wikipedia)](https://en.wikipedia.org/wiki/Dining_philosophers_problem)
- [Coffman Deadlock Conditions (Wikipedia)](https://en.wikipedia.org/wiki/Deadlock#Necessary_conditions)
- [Earliest Deadline First (EDF) Scheduling (Wikipedia)](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
- [Binary Heap Implementation & Priority Queues](https://en.wikipedia.org/wiki/Binary_heap)

### Description of AI Usage
In accordance with Chapter II and Chapter VII of the 42 Codexion Subject, AI tools were utilized ethically and responsibly as follows:
- **Concurrency & Architecture Analysis**: AI was used to analyze concurrency bottlenecks, specifically identifying Head-of-Line (HoL) blocking in early scheduler prototypes and discussing optimal atomic grant strategies.
- **Data Structure Optimization**: AI assisted in designing the arbitrary index deletion routine (`heap_remove_at`) for the custom binary min-heap to ensure logarithmic time complexity $O(\log N)$ without breaking heap invariants.
- **Documentation & Verification**: AI was utilized to audit code conformance against the 42 Norminette guidelines and to structure technical explanations for this README.
- **Learner Responsibility**: All algorithm implementations, thread routines, mutex hierarchies, and memory management routines were reviewed, understood, and tested by the project author, who is fully prepared to explain and defend every line of code during peer evaluation.
