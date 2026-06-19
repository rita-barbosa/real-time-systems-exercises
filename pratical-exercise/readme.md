## Pratical Exercise

### Introduction

Considering the context of this problem, the task set could be implemented in different ways and by applying different policies. If no precautions were taken, meaning that no specific policy was used, the system would be susceptible to priority inversion, since two tasks (task1 and task3) share a resource and task3 has a lower priority than task1. In such a case, task1 could be blocked from executing if task3 holds the mutex lock.

To address this issue, two approaches can be applied: Priority Inheritance and Priority Ceiling.

Priority Inheritance solves this problem by temporarily raising the priority of a lower-priority task that holds a resource needed by a higher-priority task. In other words, when a higher-priority task is blocked while waiting for a shared resource, the lower priority task holding the resource inherits the higher priority until it releases the resource. However, blocking can still occur if a low-priority task holds a resource that a higher-priority task needs, or if a task inherits a higher priority due to resource contention.

Priority Ceiling, on the other hand, aims to eliminate this problem by assigning each resource a priority ceiling, which equals the highest priority of all the tasks that may use that resource. This approach prevents certain forms of blocking and potential deadlocks that may occur under the Priority Inheritance policy.

### Implementation

To compare the different approaches, the developed program accepts as input the policy to be applied: none, inherit, or ceiling.

File: [main.c](main.c)

```c
#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <sched.h>
#include <sys/syscall.h>
#include <time.h>
#include <string.h>

#define gettid() syscall(SYS_gettid)
#define NUM_THREADS 3
#define TARGET_CORE 2
#define CEILING 3

/* Global mutex, accessible to all threads */
pthread_mutex_t mutex;

/* Set thread priority under SCHED_FIFO scheduler */
int set_task_priority(int priority)
{
    struct sched_param params;
    params.sched_priority = priority;
    return pthread_setschedparam(pthread_self(), SCHED_FIFO, &params);
}

/* Set thread affinity to a specific core */
int set_task_affinity(int core)
{
    cpu_set_t cores_mask;
    CPU_ZERO(&cores_mask);
    CPU_SET(core, &cores_mask);
    return pthread_setaffinity_np(pthread_self(), sizeof(cores_mask), &cores_mask);
}

void working(int ms)
{
    long end = ms * 1000;
    for (volatile long i = 0; i < end * 100; i++)
        ;
}

void wait(struct timespec *next, int period_ms)
{
    next->tv_nsec += period_ms * 1000000L;
    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, next, NULL);
    clock_gettime(CLOCK_MONOTONIC, next);
}

void *task3_work(void *_)
{
    set_task_affinity(TARGET_CORE);
    set_task_priority(1);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (int i = 0; i < 10; ++i)
    {
        printf("TASK3 (tid %ld)\n", gettid());
        pthread_mutex_lock(&mutex);
        working(30);
        pthread_mutex_unlock(&mutex);
        working(10);
        wait(&next, 120);
    }

    return NULL;
}

void *task2_work(void *_)
{
    set_task_affinity(TARGET_CORE);
    set_task_priority(2);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (int i = 0; i < 10; ++i)
    {
        printf("TASK2 (tid %ld)\n", gettid());
        working(25);
        wait(&next, 80);
    }
    return NULL;
}

void *task1_work(void *_)
{
    set_task_affinity(TARGET_CORE);
    set_task_priority(3);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (int i = 0; i < 10; ++i)
    {
        printf("TASK1 (tid %ld)\n", gettid());
        working(5);
        pthread_mutex_lock(&mutex);
        working(15);
        pthread_mutex_unlock(&mutex);
        wait(&next, 60);
    }

    return NULL;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: %s [none|inherit|ceiling]\n", argv[0]);
        return 1;
    }
    pthread_t threads[NUM_THREADS];
    pthread_mutexattr_t mutex_attr;

    /* Initialize mutex*/
    pthread_mutexattr_init(&mutex_attr);

    if (!strcmp(argv[1], "inherit"))
        pthread_mutexattr_setprotocol(&mutex_attr, PTHREAD_PRIO_INHERIT);
    else if (!strcmp(argv[1], "ceiling"))
    {
        pthread_mutexattr_setprotocol(&mutex_attr, PTHREAD_PRIO_PROTECT);
        pthread_mutexattr_setprioceiling(&mutex_attr, 3);
    }
    else if (!strcmp(argv[1], "none"))
    {
        printf("WARNING: This option is not advised in the context of this problem since it can lead to priority inversion.\n");
        pthread_mutexattr_setprotocol(&mutex_attr, PTHREAD_PRIO_NONE);
    }

    pthread_mutex_init(&mutex, &mutex_attr);
    pthread_mutexattr_destroy(&mutex_attr);

    /* Create threads */
    pthread_t task1, task2, task3;
    pthread_create(&task1, NULL, task1_work, NULL);
    pthread_create(&task2, NULL, task2_work, NULL);
    pthread_create(&task3, NULL, task3_work, NULL);

    /* Wait for threads to complete */
    pthread_join(task1, NULL);
    pthread_join(task2, NULL);
    pthread_join(task3, NULL);

    pthread_mutex_destroy(&mutex);

    return 0;
}
```

### Results

When the program was executed with the "none" option, KernelShark traces showed the occurrence of priority inversion. Task3 blocked Task1 from executing because it was holding the mutex. In this specific case, Task2 (medium priority) did not execute during this period, so the blocking time corresponded only to the remaining execution time of Task3 until it released the mutex. However, if Task2 had been ready to run, the blocking time for Task1 could have been significantly longer.

![NO POLICY](./none/trace-none.png)

When the program was executed with the "inherit" option, Priority Inheritance was applied. This meant that when Task1 (high priority) was blocked waiting for the mutex held by Task3 (low priority), Task3 temporarily inherited the priority of Task1. This behavior could be clearly observed in KernelShark, as Task3 preempted Task2 (medium priority) and executed until it released the mutex. Without Priority Inheritance, Task2 would have continued executing before Task3 could run again, increasing the blocking time for Task1.

![INHERITANCE](./inherit/trace-inherit.png)

Now in the case of running the program with option "ceiling", that meant that task3 would would execute with the defined ceiling priority, in this case equal to task1 priority. In kernelshark this could be seen because when the tasks arrived almost at the same time task3 executed before task2 which meant that it had a higher priority than task2. As a note, task1 executed before task3 since it arrived a bit before task3. If they had arrived at the same instance task3 could have been the one to execute first since task1 and task3 have the same priority.

When the program was executed with the "ceiling" option, Task3 executed with the defined ceiling priority, in this case equal to Task1’s priority. KernelShark confirmed this behavior, as Task3 executed before Task2, indicating that it had a higher priority. It is also worth noting that Task1 executed before Task3 because it arrived slightly earlier. If both had arrived simultaneously, Task3 could have executed first since both tasks shared the same priority level.

![CEILING](./ceiling/trace-ceiling.png)

## Conclusions

In conclusion, Priority Ceiling is the preferred approach. Although it is more complex than Priority Inheritance, it prevents deadlocks and minimizes blocking times.
