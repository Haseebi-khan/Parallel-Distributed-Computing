# **OpenMP Complete Quick Reference (C/C++)**

OpenMP is used for **shared-memory parallel programming**. It allows you to execute loops, sections, and tasks across multiple CPU threads.

Below is a compact cheat sheet covering the major OpenMP directives, clauses, functions, and environment variables.

## **1. OpenMP directives**

| Directive                       | What it does                                             |
| ------------------------------- | -------------------------------------------------------- |
| `#pragma omp parallel`          | Creates multiple threads.                                |
| `#pragma omp for`               | Divides loop iterations among threads.                   |
| `#pragma omp parallel for`      | Creates threads and distributes loop iterations.         |
| `#pragma omp sections`          | Divides independent code sections among threads.         |
| `#pragma omp section`           | Defines an individual section of work.                   |
| `#pragma omp single`            | Executes code by only one thread.                        |
| `#pragma omp master`            | Executes code only on the master thread.                 |
| `#pragma omp masked`            | Executes code on one selected thread.                    |
| `#pragma omp task`              | Creates an independent task.                             |
| `#pragma omp taskwait`          | Waits for child tasks to finish.                         |
| `#pragma omp taskgroup`         | Waits for tasks in a group.                              |
| `#pragma omp simd`              | Enables SIMD vectorization.                              |
| `#pragma omp parallel for simd` | Parallelizes and vectorizes a loop.                      |
| `#pragma omp barrier`           | Synchronizes all threads.                                |
| `#pragma omp critical`          | Allows one thread at a time into a code block.           |
| `#pragma omp atomic`            | Protects a simple memory operation.                      |
| `#pragma omp ordered`           | Executes loop iterations in order where specified.       |
| `#pragma omp flush`             | Synchronizes memory visibility.                          |
| `#pragma omp threadprivate`     | Gives each thread its own persistent copy of a variable. |
| `#pragma omp declare simd`      | Creates SIMD versions of functions.                      |
| `#pragma omp declare reduction` | Defines a custom reduction operation.                    |
| `#pragma omp target`            | Executes code on a target device, such as a GPU.         |
| `#pragma omp teams`             | Creates teams of threads on a target device.             |
| `#pragma omp distribute`        | Distributes loop iterations among teams.                 |

## **2. OpenMP clauses**

These are commonly written alongside directives.

| Clause              | What it does                                       |
| ------------------- | -------------------------------------------------- |
| `private(x)`        | Each thread gets its own uninitialized copy.       |
| `shared(x)`         | All threads share the same variable.               |
| `firstprivate(x)`   | Private copy initialized with original value.      |
| `lastprivate(x)`    | Copies the last logical iteration's value outside. |
| `reduction(+:x)`    | Combines thread-local values using addition.       |
| `reduction(*:x)`    | Combines values using multiplication.              |
| `default(none)`     | Requires explicit data-sharing declarations.       |
| `default(shared)`   | Makes variables shared by default.                 |
| `num_threads(n)`    | Specifies the number of threads.                   |
| `if(condition)`     | Enables parallel execution conditionally.          |
| `schedule(static)`  | Assigns fixed chunks of iterations.                |
| `schedule(dynamic)` | Threads dynamically take available chunks.         |
| `schedule(guided)`  | Assigns decreasing chunk sizes dynamically.        |
| `schedule(runtime)` | Uses runtime scheduling settings.                  |
| `collapse(n)`       | Combines nested loops for parallelization.         |
| `nowait`            | Removes the implicit waiting barrier.              |
| `ordered`           | Enables ordered execution in a loop.               |
| `copyin(x)`         | Copies master thread's threadprivate value.        |
| `copyprivate(x)`    | Shares a private value from a single thread.       |
| `proc_bind(close)`  | Keeps threads close to their parent/place.         |
| `proc_bind(spread)` | Spreads threads across places.                     |
| `untied`            | Allows a task to resume on another thread.         |
| `final(condition)`  | Makes a task and its descendants final.            |
| `mergeable`         | Allows task merging optimization.                  |
| `depend(in:x)`      | Task depends on input data.                        |
| `depend(out:x)`     | Task produces output data.                         |
| `depend(inout:x)`   | Task reads and modifies data.                      |

## **3. Loop scheduling types**

Very important for parallel loop assignments.

| Schedule     | Meaning                                         |
| ------------ | ----------------------------------------------- |
| `static`     | Divides iterations beforehand.                  |
| `static, 2`  | Assigns chunks of 2 iterations cyclically.      |
| `dynamic`    | Threads request more work when available.       |
| `dynamic, 4` | Dynamically assigns chunks of 4 iterations.     |
| `guided`     | Starts with large chunks, gradually decreases.  |
| `runtime`    | Scheduling decided through environment/runtime. |
| `auto`       | Compiler/runtime chooses scheduling.            |

Example:

```
#pragma omp parallel for schedule(static)
for (int i = 0; i < 100; i++) {
    // Work
}
```

## **4. Synchronization directives**

| Directive   | Purpose                                  |
| ----------- | ---------------------------------------- |
| `barrier`   | All threads wait here.                   |
| `critical`  | One thread accesses the block at a time. |
| `atomic`    | Protects a single memory operation.      |
| `ordered`   | Preserves specified execution order.     |
| `flush`     | Makes memory updates visible.            |
| `taskwait`  | Waits for child tasks.                   |
| `taskgroup` | Waits for a task group.                  |

## **5. OpenMP runtime functions**

Include:

```
#include <omp.h>
```

| Function                 | What it does                                             |
| ------------------------ | -------------------------------------------------------- |
| `omp_get_thread_num()`   | Returns current thread ID.                               |
| `omp_get_num_threads()`  | Returns number of active team threads.                   |
| `omp_get_max_threads()`  | Returns maximum available threads for a parallel region. |
| `omp_set_num_threads(n)` | Sets requested thread count.                             |
| `omp_get_num_procs()`    | Returns available processors.                            |
| `omp_get_wtime()`        | Returns wall-clock time.                                 |
| `omp_get_wtick()`        | Returns timer resolution.                                |
| `omp_in_parallel()`      | Checks whether currently inside parallel region.         |
| `omp_get_level()`        | Returns current parallel nesting level.                  |
| `omp_get_num_devices()`  | Returns number of target devices.                        |
| `omp_get_wtime()`        | Measures execution time.                                 |
| `omp_set_dynamic(1)`     | Allows runtime to adjust thread count.                   |
| `omp_get_dynamic()`      | Checks dynamic thread adjustment.                        |
| `omp_set_nested(1)`      | Enables nested parallelism (legacy interface).           |

## **6. OpenMP environment variables**

| Variable                | Purpose                                     |
| ----------------------- | ------------------------------------------- |
| `OMP_NUM_THREADS`       | Sets number of threads.                     |
| `OMP_SCHEDULE`          | Sets runtime loop scheduling.               |
| `OMP_DYNAMIC`           | Enables/disables dynamic thread adjustment. |
| `OMP_NESTED`            | Controls nested parallelism (legacy).       |
| `OMP_PROC_BIND`         | Controls thread binding.                    |
| `OMP_PLACES`            | Defines thread placement.                   |
| `OMP_STACKSIZE`         | Sets thread stack size.                     |
| `OMP_WAIT_POLICY`       | Controls thread waiting behavior.           |
| `OMP_MAX_ACTIVE_LEVELS` | Sets maximum active nested parallel levels. |
| `OMP_DISPLAY_ENV`       | Displays OpenMP environment settings.       |

## **7. Three important loop patterns**

Since you're working with serial-to-parallel C++ programs involving three nested loops, these are particularly important.

**A. Parallelize the outer loop**

```
#pragma omp parallel for
for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
        for (int k = 0; k < N; k++) {
            // Work
        }
    }
}
```

**B. Parallelize two outer loops**

```
#pragma omp parallel for collapse(2)
for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
        for (int k = 0; k < N; k++) {
            // Work
        }
    }
}
```

**C. Parallelize all three loops**

```
#pragma omp parallel for collapse(3)
for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
        for (int k = 0; k < N; k++) {
            // Work
        }
    }
}
```

Note: `collapse(3)` combines the three loops into one iteration space. Use it only when the loops satisfy OpenMP's canonical loop requirements and their dependencies permit parallel execution.

## **8. Compile and execute**

Compile using GCC:

```
g++ -fopenmp -O2 main.cpp -o main
```

Run:

```
./main
```

Specify threads:

```
OMP_NUM_THREADS=4 ./main
```

## **9. Most important directives to memorize**

Priority for exams and practicals

| Priority | Directive      | Remember                 |
| -------- | -------------- | ------------------------ |
| 1        | `parallel`     | Create threads           |
| 2        | `for`          | Distribute iterations    |
| 3        | `parallel for` | Parallel loop            |
| 4        | `collapse(n)`  | Parallelize nested loops |
| 5        | `reduction`    | Combine results          |
| 6        | `private`      | Separate variables       |
| 7        | `shared`       | Common variables         |
| 8        | `critical`     | Protect code block       |
| 9        | `atomic`       | Protect operation        |
| 10       | `barrier`      | Synchronize threads      |
| 11       | `sections`     | Independent workloads    |
| 12       | `single`       | One thread executes      |
| 13       | `schedule`     | Distribute iterations    |
| 14       | `task`         | Independent tasks        |
| 15       | `simd`         | Vectorize operations     |

**My recommendation:** Master `parallel`, `for`, `collapse`, `reduction`, `private`, `shared`, `schedule`, `critical`, and `atomic` first. These are the most useful for your OpenMP loop-parallelization and performance assignments.