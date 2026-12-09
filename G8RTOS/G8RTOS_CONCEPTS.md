# G8RTOS — How It Actually Works

A concept-by-concept walkthrough of your RTOS, written directly from the code in this
repo (`G8RTOS_Scheduler.c/h`, `G8RTOS_Semaphores.c/h`, `G8RTOS_IPC.c/h`,
`G8RTOS_CriticalSection.s`, `G8RTOS_SchedulerASM.s`, `G8RTOS_Structures.h`). Every claim
below is tied to a specific line of your code so you can re-derive it later without
having to trust this file blindly.

Target: ARM Cortex-M (Tiva/TM4C, TI-RTOS driverlib). Preemptive, priority-based,
round-robin-among-equals scheduler using the two classic Cortex-M exceptions for
context switching: **SysTick** (the heartbeat) and **PendSV** (the actual switch).

---

## 1. The mental model

There is exactly one array of `MAX_THREADS` (14) `tcb_t` slots (`tcbs[]`) and one array
of matching stacks (`Stacks[MAX_THREADS][STACKSIZE]`), both static, both fixed-size —
this RTOS never calls `malloc`. "Creating a thread" really means "claim a slot, write a
fake initial stack frame into it, and splice it into a circular linked list." "Running a
thread" means "the CPU's SP register currently points into that thread's private stack
slice, and interrupts periodically save/restore it."

Three independent things are scheduled:

| Kind | Data structure | Trigger | Example use |
|---|---|---|---|
| **Threads** | `tcb_t` circular doubly-linked list | Time-sliced by SysTick → PendSV | Your normal application tasks |
| **Periodic events (Pthreads)** | `ptcb_t` circular doubly-linked list | Checked every SysTick against `SystemTime` | "run this every 5ms" style callbacks |
| **Aperiodic events** | Plain NVIC hardware interrupts | Hardware IRQ fires | ISR-driven work (button press, UART RX, etc.) |

---

## 2. The Thread Control Block (TCB)

```c
typedef struct tcb_t {
    uint32_t *stackPointer;     // MUST be first field — asm indexes it at offset 0
    struct tcb_t *nextTCB;
    struct tcb_t *previousTCB;
    semaphore_t *blocked;       // NULL/0 = runnable; non-NULL = pointer to semaphore blocking it
    uint32_t sleepCount;        // absolute SystemTime at which thread should wake
    bool asleep;
    uint8_t priority;           // LOWER NUMBER = HIGHER PRIORITY
    bool isAlive;
    char threadName[MAX_NAME_LENGTH];
    threadID_t ThreadID;
} tcb_t;
```

**Why `stackPointer` must be the first field:** `G8RTOS_SchedulerASM.s` does
`LDR R1, [R0]` to get `RunPt`, then `LDR SP, [R1]` to load the thread's saved stack
pointer directly from offset 0 of the TCB. If you ever reorder this struct, the context
switch silently corrupts state. This is the single most fragile coupling in the whole
codebase — C struct layout and hand-written assembly have to agree, with the compiler
giving you zero warning if they drift apart.

**Priority convention:** in `G8RTOS_Scheduler()`, the scheduler starts
`best_pri = 254` and keeps whichever thread has `priority < best_pri`. So **0 is the
highest priority**, 254+ is effectively "never picked." This is the opposite of what
"priority 10 > priority 1" intuition suggests — worth remembering when you call
`G8RTOS_AddThread`.

`blocked` doing double duty as both a boolean ("am I blocked?") and a pointer ("blocked
*on what*?") is how the semaphore signal path finds the right thread to wake — see §6.

---

## 3. The thread list: a circular doubly-linked list, always

There is no separate "ready queue" vs "all threads list." One list holds everything —
running, ready, blocked, and asleep threads all live in the same circular
`nextTCB`/`previousTCB` ring. Blocked/asleep threads aren't removed from the ring; the
scheduler just skips them when picking who runs next (§5). This keeps insertion/removal
O(1) at the cost of the scheduler doing an O(n) sweep every context switch — fine at
`MAX_THREADS = 14`.

`G8RTOS_AddThread` (`G8RTOS_Scheduler.c:190`) does the splice:

```c
new_tcb->nextTCB = first_tcb;
new_tcb->previousTCB = last_tcb;
last_tcb->nextTCB = new_tcb;
first_tcb->previousTCB = new_tcb;
```

Standard "insert before head in a circular list" pattern — insert new node between the
current tail and `RunPt` (treated as head).

**Slot reuse:** before appending a brand-new slot, it first scans for a dead thread
(`!tcbs[j].isAlive`) and reuses that slot/stack memory. This is why `G8RTOS_KillThread`
just sets `isAlive = false` and unlinks — it doesn't zero the stack, it just marks the
slot available for the next `AddThread` call to overwrite.

---

## 4. Faking a stack frame: how a brand-new thread starts running

This is the part that looks like magic the first time you write an RTOS. A new thread
has never run, so there's no real saved context to restore — you *fabricate* one that
looks exactly like what a real context switch would have produced, so the same restore
code path (`G8RTOS_Start` / the tail of `PendSV_Handler`) works uniformly whether a
thread is brand new or has run a thousand times.

`G8RTOS_AddThread` builds this by hand, writing straight into the top of the thread's
private stack array (`Stacks[idx][STACKSIZE-16]` through `[STACKSIZE-1]`):

```
Stacks[idx][STACKSIZE-1]  = THUMBBIT (0x01000000)   // xPSR — Thumb bit MUST be set on Cortex-M
Stacks[idx][STACKSIZE-2]  = threadToAdd              // PC — where BX LR will jump on first run
Stacks[idx][STACKSIZE-3..-8] = 0                     // LR, R12, R3, R2, R1, R0 (hardware-stacked regs)
Stacks[idx][STACKSIZE-9..-16] = 0                    // R11..R4 (software-stacked regs)
```

`stackPointer` is set to `&Stacks[idx][STACKSIZE-16]` — 16 words down from the top,
i.e. pointing at the *bottom* of this fake frame (stacks grow down on ARM).

This exactly mirrors the two halves of a Cortex-M exception stack frame:
- **Hardware-stacked** (R0-R3, R12, LR, PC, xPSR): normally auto-pushed by the CPU on
  exception entry. Here you push it by hand since no real exception ever happened.
- **Software-stacked** (R4-R11): normally pushed explicitly by `PendSV_Handler`'s
  `PUSH {R4-R11}`. Faked as zero here since they hold no meaningful prior state for a
  thread that's never executed.

When this thread is first scheduled, the restore code pops R4-R11, then `BX LR`
pop-restores R0-R3/R12/LR/PC/xPSR — landing PC at `threadToAdd` with the Thumb bit set.
The thread thinks it just "returned from an interrupt" into its own function.

---

## 5. Context switching: SysTick + PendSV

### Why two separate handlers?

`SysTick_Handler` runs at the SysTick exception priority and does the *decision-making*
(whose turn is it, whose sleep expired, which periodic handler is due). `PendSV_Handler`
does the *mechanical* stack-swap. Both are pinned to the **lowest** interrupt priority
(`IntPrioritySet(FAULT_SYSTICK, 0xE0)`, same for `PendSV`, in `G8RTOS_Launch`) so that a
context switch never preempts a real hardware ISR mid-flight — PendSV only fires once
everything more urgent has finished. This is the standard Cortex-M idiom: SysTick
requests a switch by setting the PendSV pending bit
(`HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV`) rather than switching itself, so the
actual stack-swap always happens at the lowest priority and can't stack up recursively.

### `SysTick_Handler` (fires every 1ms, `SysTickPeriodSet(SysCtlClockGet()/1000)`)

1. `SystemTime++` — the RTOS's tick counter, the basis for all timing.
2. Walk the periodic-thread ring (`ptcbs`); for any whose `executeTime <= SystemTime`,
   call its handler directly (**in interrupt context**, not as a separate thread — see
   §8) and reschedule it (`executeTime = SystemTime + period`).
3. Walk the *thread* ring; for any thread with `asleep == true` whose `sleepCount <=
   SystemTime`, clear `asleep` — waking it up.
4. Pend PendSV to actually perform the switch.

Note step 2/3 both walk the full thread/pthread rings on *every single tick* — O(n)
per ms. At `MAX_THREADS=14`/`MAX_PTHREADS=3` this is negligible, but it's why these
arrays are capped small rather than dynamically sized.

### `PendSV_Handler` (`G8RTOS_SchedulerASM.s`)

```
CPSID I                  ; no interrupts during the switch itself
PUSH {R4-R11}             ; finish saving the OLD thread's software context
STR SP, [RunPt->sp]       ; stash the OLD thread's stack pointer into its TCB
BL G8RTOS_Scheduler       ; C function: picks new RunPt (see §6)
LDR SP, [RunPt->sp]       ; load the NEW thread's stack pointer
POP {R4-R11}              ; restore NEW thread's software context
CPSIE I
BX LR                     ; hardware pops R0-R3/R12/LR/PC/xPSR — resumes NEW thread
```

The elegant trick: `BX LR` here isn't "return from this function," it's "return from
the *exception*." Since PendSV is itself an ARM exception, the same `BX LR` epilogue
that would normally resume the interrupted code instead resumes whatever context is now
sitting at the top of the (new) stack — which is either a previously-suspended real
thread, or a fabricated frame from §4. The CPU can't tell the difference, which is the
entire point.

### `G8RTOS_Start` — bootstrapping the very first thread

Same restore sequence as the tail of `PendSV_Handler`, but standalone (not inside a real
exception) because there's no "old thread" to save on the very first launch. It's called
once from `G8RTOS_Launch()` after `RunPt = &tcbs[0]` is set, and never returns — it `BX
LR`s straight into your first thread's fake frame.

---

## 6. The scheduler algorithm — `G8RTOS_Scheduler()`

Runs in C, called from `PendSV_Handler`, so it executes with interrupts disabled and
directly manipulates the global `RunPt`. Two passes over the ring:

**Pass 1 — reap dead threads.** Walk the whole ring; for any `isAlive == false`, unlink
it (`prev->next = pt->next; next->prev = pt->prev`). This is where a thread killed by
`G8RTOS_KillThread` while some *other* thread was running actually gets physically
removed from the list — killing just flags it, the *next* scheduler pass does the
unlink.

**Pass 2 — priority pick.** Starting from `RunPt->nextTCB` (i.e., always looks *past*
the currently running thread first — this is what gives equal-priority threads
round-robin fairness instead of the same one always winning ties), walk `NumberOfThreads`
nodes. Skip anything with `blocked != 0` or `asleep == true`. Track the lowest
`priority` value seen (`0` beats everything). Whoever has the smallest priority number
among eligible threads becomes the new `RunPt`.

Because the search starts at `RunPt->nextTCB` and circles all the way around
(`NumberOfThreads` steps in a ring of that length wraps back to `RunPt` itself as the
last candidate), the currently running thread *is* still eligible to win again — e.g. if
it's the only unblocked, highest-priority thread, it keeps running.

**If literally every thread is blocked or asleep**, `best` stays `0` (initialized before
the loop) and `RunPt = best` sets `RunPt` to a null pointer — this RTOS has no idle
thread, so that's a real gap: if your application logic can put every single thread to
sleep/block simultaneously, the next context switch dereferences a null TCB pointer and
hard-faults. Worth keeping one always-runnable low-priority thread around (a classic
"idle task") if you ever hit this.

---

## 7. Critical sections — `StartCriticalSection` / `EndCriticalSection`

```asm
StartCriticalSection:
    MRS R0, PRIMASK      ; save whether interrupts were already off
    CPSID I               ; disable interrupts
    BX LR                 ; return old PRIMASK value

EndCriticalSection:
    MSR PRIMASK, R0       ; restore whatever PRIMASK was before
    BX LR
```

This is the **save/restore** pattern, not a blind enable/disable — deliberately, so
critical sections nest correctly. If code that's already inside a critical section calls
another function that also starts/ends one, the inner `EndCriticalSection` restores
PRIMASK to "still disabled" (because that's what `StartCriticalSection` captured),
rather than an inner call accidentally re-enabling interrupts that the outer caller
still needed masked. Every mutator of shared RTOS state (`G8RTOS_AddThread`,
`G8RTOS_KillThread`, `G8RTOS_InitSemaphore`, `G8RTOS_WaitSemaphore`,
`G8RTOS_SignalSemaphore`, `G8RTOS_Add_PeriodicEvent`, `G8RTOS_Add_APeriodicEvent`)
wraps its work in one of these — PRIMASK-masking is how this single-core RTOS gets
mutual exclusion against both other threads *and* ISRs (SysTick/PendSV themselves are
interrupts) without needing a separate spinlock primitive.

---

## 8. Sleeping — `sleep(durationMS)`

```c
void sleep(uint32_t durationMS) {
    RunPt->sleepCount = durationMS + SystemTime;   // absolute wake time, not a countdown
    RunPt->asleep = 1;
    HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV;  // give up the CPU immediately
}
```

Two things worth internalizing:

1. **Absolute, not relative.** `sleepCount` stores the *target* `SystemTime`, computed
   once. `SysTick_Handler` just compares `sleepCount <= SystemTime` every tick — no
   decrementing counter, no drift accumulation from delayed wakeups.
2. **Sleeping doesn't remove you from the ring.** Exactly like blocked threads (§6), a
   sleeping thread stays linked; the scheduler's pass-2 filter (`asleep == false`) is
   what keeps it from being picked. The 1ms SysTick tick is also your sleep-resolution
   floor — `sleep(1)` and `sleep(0)` behave close to identically since wake-checking only
   happens once per tick.
3. Calling `sleep()` immediately pends PendSV — you don't wait for the next natural tick
   to yield, you give up the CPU voluntarily right then, same as blocking on a semaphore.

---

## 9. Semaphores — counting semaphores as the one true primitive

```c
typedef int32_t semaphore_t;   // just a signed int — no struct, no queue
```

That's it — a semaphore *is* an `int32_t`. All synchronization in this RTOS (mutexes,
counting resources, producer/consumer signaling in the FIFO) is built from this one
primitive plus the scheduler's blocked-thread mechanism.

### `G8RTOS_WaitSemaphore` (the "P" / "down" / "acquire" operation)

```c
IBit_State = StartCriticalSection();
(*s)--;
if (*s < 0) {
    RunPt->blocked = s;                 // remember WHICH semaphore is blocking me
    EndCriticalSection(IBit_State);
    HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV;  // yield NOW
    return;
}
EndCriticalSection(IBit_State);
```

Important nuance: **the code comment says "spin-locks" but it does not actually
busy-wait** — it decrements, and if the result went negative it stores a pointer to the
semaphore in `RunPt->blocked` and immediately triggers a real context switch, exactly
like `sleep()`. The scheduler's pass-2 filter then skips this thread entirely
(`pt->blocked == 0` check) until something signals it. This is true blocking, not
polling — CPU cycles aren't wasted rechecking the semaphore. (If you ever see the
"spin-locks" comment and get confused later, that's stale — the mechanism is
interrupt-driven wake, not a spin loop.)

The counter going negative is meaningful: a semaphore value of `-3` means "3 threads
are currently blocked waiting on this," not just "unavailable." That's the classic
counting-semaphore invariant.

### `G8RTOS_SignalSemaphore` (the "V" / "up" / "release" operation)

```c
IBit_State = StartCriticalSection();
(*s) = (*s) + 1;
if ((*s) <= 0) {                         // someone is (was) waiting
    tcb_t *pt = RunPt->nextTCB;
    while (pt->blocked != s) {           // linear search the ring for the waiter
        pt = pt->nextTCB;
    }
    pt->blocked = 0;                     // un-block it — it's eligible next scheduler pass
    EndCriticalSection(IBit_State);
    HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV;
    return;
}
EndCriticalSection(IBit_State);
```

Note this only wakes **one** waiter per signal (correct semaphore semantics — count
went up by exactly one, so exactly one blocked decrement's worth of capacity opened up).
The `while (pt->blocked != s)` search assumes there *is* a matching blocked thread
whenever `*s <= 0` after incrementing — true by the invariant above, but it does mean a
`SignalSemaphore` call on a semaphore no live thread is actually blocked on (a logic bug
elsewhere) would spin forever walking the ring, since there's no bound/timeout on that
search.

### Semaphores as mutexes

There's no separate mutex type in this codebase — a **binary semaphore** (init value
`1`) *is* the mutex. You can see this directly in `G8RTOS_IPC.c`:

```c
G8RTOS_InitSemaphore(&(f->mutex), 1);   // 1 = unlocked, 1 permit available
```

`Wait` on it to lock (decrements to 0, next waiter would block), `Signal` to unlock
(increments back to 1, waking anyone blocked). This is the standard "counting semaphore
with N=1" == mutex reduction — no priority inheritance, no ownership tracking, no
recursive-lock detection. If you deadlock, it'll be a silent hang, not an assertion.

---

## 10. IPC: FIFOs built from two semaphores

`G8RTOS_IPC.c` implements a bounded circular buffer per FIFO slot (4 FIFOs max, 16
entries each), and it's a clean textbook producer/consumer:

```c
typedef struct G8RTOS_FIFO_t {
    int32_t buffer[16];
    int32_t *head, *tail;
    uint32_t lostData;
    semaphore_t currentSize;   // COUNTING semaphore: how many items are available to read
    semaphore_t mutex;         // BINARY semaphore: protects the buffer/pointers themselves
} G8RTOS_FIFO_t;
```

- `currentSize` starts at `0` and is `Signal`'d after every write, `Wait`'d before every
  read — this is the "block the reader until data exists" mechanism. A reader calling
  `G8RTOS_ReadFIFO` on an empty FIFO doesn't spin or return an error; it *blocks* (via
  `WaitSemaphore`) until a writer produces something.
- `mutex` guards the actual pointer bookkeeping so a read and a write (or two
  concurrent reads) can't race on `head`/`tail`.

One asymmetry worth noticing: `G8RTOS_ReadFIFO` takes `mutex` around its whole body, but
`G8RTOS_WriteFIFO` **does not** take `mutex` at all — it mutates `head`/`tail` unprotected
and only touches `currentSize` via `SignalSemaphore` (which is itself internally
critical-sectioned). That means two *concurrent writers* to the same FIFO have no mutual
exclusion against each other — fine if your application only ever has a single producer
per FIFO (a common convention), but worth knowing if you ever add a second writer thread
to the same FIFO index, since `tail`/`lostData` updates could race.

Overflow handling: when `nextTail == head` (buffer full), `G8RTOS_WriteFIFO` overwrites
the oldest entry, bumps `head` forward (evicting it), increments `lostData`, and returns
`-1` — a fixed-size ring buffer with drop-oldest overflow, not a blocking write.

---

## 11. Periodic threads vs. aperiodic events — two very different "not a regular
thread" mechanisms

It's easy to conflate these; they work nothing alike under the hood.

### Periodic events (`ptcb_t`, `G8RTOS_Add_PeriodicEvent`)

A `ptcb_t` is *not* a thread — it has no stack pointer, no TCB, no context switch
involved. It's just `{handler, period, executeTime}` in its own circular ring
(`ptcbs[]`, capped at `MAX_PTHREADS = 3`). `SysTick_Handler` calls `Pcurr->handler()`
**directly, as a plain function call, from within the SysTick ISR itself**, whenever
`SystemTime >= executeTime`. Consequences:
- It runs with interrupts... at whatever state SysTick's ISR leaves them (effectively
  interrupt context) — no RTOS blocking primitives are safe to call from a periodic
  handler (don't `sleep()` or `WaitSemaphore` inside one).
- It must be fast — every periodic handler that's due runs back-to-back inside a single
  SysTick tick, delaying the eventual PendSV/scheduler pass and every other periodic
  handler due that same tick.
- Only 3 slots total (`MAX_PTHREADS`), unlike the 14 for real threads.

### Aperiodic events (`G8RTOS_Add_APeriodicEvent`)

These are just a thin wrapper around the Cortex-M NVIC itself — `IntRegister(IRQn,
handler)`, `IntPrioritySet(IRQn, priority<<5)`, `IntEnable(IRQn)`. No G8RTOS scheduling
involved at all; it's literally registering a normal hardware ISR. The RTOS's only
value-add here is validating `priority` (must be ≤ 6) and `IRQn` (1..155) and wrapping
registration in a critical section. Priority is shifted `<<5` because Tiva NVIC priority
registers use only the top 3 bits of a byte.

---

## 12. Thread lifecycle — add, kill, kill-self

- **`G8RTOS_AddThread`**: critical-sectioned, reuses a dead slot if one exists (else
  grows into a fresh slot), links into the ring, fabricates the initial stack frame
  (§4). Returns `THREAD_LIMIT_REACHED` if all 14 slots are live.
- **`G8RTOS_KillThread(threadID)`**: refuses if only 1 thread remains
  (`CANNOT_KILL_LAST_THREAD` — this RTOS has no concept of "idle," so it must always
  have at least one runnable thread, tying back to the §6 gap). Marks `isAlive = false`
  and, if the target isn't the currently running thread, unlinks it immediately;
  otherwise it stays linked (still marked dead) and gets unlinked lazily by the next
  `G8RTOS_Scheduler()` pass-1 sweep (§6) — you can't unlink your own list node out from
  under yourself mid-execution, hence the lazy-reap design.
- **`G8RTOS_KillSelf`**: literally just `G8RTOS_KillThread(RunPt->ThreadID)` — no special
  case, killing self and killing another thread are the same code path.
- Killing the *currently running* thread pends PendSV immediately afterward so it
  actually stops executing right away rather than finishing out whatever it was doing
  until the next natural tick.

---

## 13. Quick reference: which primitive do I reach for?

| I want to... | Use |
|---|---|
| Pause a thread for a fixed time | `sleep(ms)` |
| Protect a shared resource / critical region between threads | binary semaphore (init `1`) as mutex — `WaitSemaphore`/`SignalSemaphore` |
| Wait for N units of a resource, block until available | counting semaphore, init to N |
| Pass a stream of values between two threads/ISRs | `G8RTOS_InitFIFO` / `Read`/`WriteFIFO` |
| Run a short callback on a fixed schedule, no thread needed | `G8RTOS_Add_PeriodicEvent` |
| React to real hardware interrupts | `G8RTOS_Add_APeriodicEvent` |
| Protect a tiny non-blocking sequence of instructions (not a full mutex — no blocking, no scheduler involvement) | `StartCriticalSection`/`EndCriticalSection` directly |

---

## 14. Things to watch out for (from reading the code, not from theory)

1. **No idle thread** — if every thread can simultaneously be asleep/blocked, pass-2 of
   `G8RTOS_Scheduler` sets `RunPt` to `0` and the next context switch dereferences a
   null pointer. Keep one thread always eligible, or add an idle task.
2. **`tcb_t` field order is load-bearing** — the assembly hardcodes offset 0 as the
   stack pointer. Never reorder `stackPointer` out of first position.
3. **Priority is inverted from intuition** — 0 is highest, larger numbers are lower
   priority.
4. **`SignalSemaphore`'s waiter search has no bailout** — it assumes a matching blocked
   thread always exists when `*s <= 0`. A stray extra signal call would infinite-loop
   the ring search.
5. **`G8RTOS_WriteFIFO` has no mutex around its own body** — safe for single-producer
   FIFOs only.
6. **Periodic-thread handlers run inside `SysTick_Handler`** — never block/sleep inside
   one; keep them short since they can starve the scheduler tick and each other.
