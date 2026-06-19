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

/* Compute next arrival time */
struct timespec next_arrival(struct timespec previous, struct timespec period)
{
    struct timespec next;
    next.tv_sec = previous.tv_sec + period.tv_sec;
    next.tv_nsec = previous.tv_nsec + period.tv_nsec;

    if (next.tv_nsec > 1000000000L)
    {
        next.tv_nsec -= 1000000000L;
        next.tv_sec++;
    }
    return next;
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

// Medium Priority Task (T2)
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

    /* Initialize mutex with default protocol */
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
        pthread_mutexattr_setprotocol(&mutex_attr, PTHREAD_PRIO_NONE); // implemented to compare with other policies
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