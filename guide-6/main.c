#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sched.h>
#include <sys/syscall.h>
#include <time.h>
#include <string.h>
#define gettid() syscall(SYS_gettid)

// DISCLAIMERS
// The solution demo assumes that for the sake of simplicity all tasks have 10 job occurrences.
// The solution demo assumes that for the sake of simplicity all tasks arrive at instant 0.

pthread_mutex_t mtx;
// Helper that sleeps until next activation
// Takes 'next' which is the time the task started, and waits for instant next + period which is
// the deadline, it then updates the start instant to be at the previous deadline
void wait_next_period(struct timespec *next, int period_ms)
{
    next->tv_nsec += period_ms * 1000000L;
    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, next, NULL);
    clock_gettime(CLOCK_MONOTONIC, next);
}

// This function sets the thread priority according to received parameters using SCHED_FIFO
// SCHED_FIFO behaves identically to a fixed priority scheduling approach considering that tasks with a higher priority skip ahead in th// e queue if the tasks there have a lower priority
void set_prio(int prio)
{
    struct sched_param sp = {.sched_priority = prio};
    if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) != 0)
    {
        perror("pthread_setschedparam");
        exit(1);
    }
}

// This function will simply make the calling thread pin itself to core 0, using pthread_self() and pthread_setaffinity_np/3
void pin_cpu0()
{
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(0, &cpuset);
    if (pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset) != 0)
    {
        perror("pthread_setaffinity_np");
        exit(1);
    }
}

// This is simply a function to simulate an execution time while using a shared resource, it's not
// incredibly accurate but it works for the purpose of the demonstration
void busy_ms(long milliseconds)
{
    struct timespec start, now;
    clock_gettime(CLOCK_MONOTONIC, &start);

    long target_ns = milliseconds * 1000000L;
    long elapsed_ns;

    do
    {
        clock_gettime(CLOCK_MONOTONIC, &now);
        elapsed_ns = (now.tv_sec - start.tv_sec) * 1000000000L +
                     (now.tv_nsec - start.tv_nsec);
    } while (elapsed_ns < target_ns);
}

// Lowest Priority Task (T3)
void *low(void *_)
{
    pin_cpu0();
    set_prio(20);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (int i = 0; i < 10; ++i)
    {
        // printf("L (tid %ld): locking mutex\n", gettid());
        //  Not busy before access (C1 = 0);
        pthread_mutex_lock(&mtx);
        // printf("L: holding mutex (working)\n");
        busy_ms(30); // C2 = 30
        // printf("L: unlocking mutex\n");
        pthread_mutex_unlock(&mtx);
        busy_ms(10); // C3 = 10;

        wait_next_period(&next, 120);
    }

    return NULL;
}

// Medium Priority Task (T2)
void *med(void *_)
{
    pin_cpu0();
    set_prio(40);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (int i = 0; i < 10; ++i)
    {
        // printf("M (tid %ld): running CPU work\n", gettid());
        busy_ms(25); // C1 = 25
        // printf("M: done\n");

        wait_next_period(&next, 80);
    }
    return NULL;
}

// Highest Priority Task (T1)
void *high(void *_)
{
    pin_cpu0();
    set_prio(60);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (int i = 0; i < 10; ++i)
    {
        busy_ms(5); // C1 = 5
        pthread_mutex_lock(&mtx);
        busy_ms(15); // C2 = 15
        // printf("H: got mutex!\n");
        pthread_mutex_unlock(&mtx);

        wait_next_period(&next, 60);
    }

    return NULL;
}

int main(int argc, char **argv)
{
    // Initiates mutex attribute to serve for priority inheritance
    // Note: Priority inheritance is used in this case to prevent priority inversion problems.
    // Inversion is very likely to happen in this context considering T2 doesn't use the resource, meaning
    // that due to it's high C1 time it is likely to block C1.
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_setprotocol(&a, PTHREAD_PRIO_INHERIT);

    // We initiate the mutex which is the solution's stand in for the shared 'resource' between T1 and T3

    pthread_mutex_init(&mtx, &a);
    // pthread_mutex_init(&mtx, NULL);

    // Creating the threads
    pthread_t l, m, h;
    pthread_create(&l, NULL, low, NULL);
    pthread_create(&m, NULL, med, NULL);
    pthread_create(&h, NULL, high, NULL);

    // Waiting for threads to wrap up
    pthread_join(l, NULL);
    pthread_join(m, NULL);
    pthread_join(h, NULL);

    // Destroying the mutex and it's attribute
    pthread_mutex_destroy(&mtx);
    pthread_mutexattr_destroy(&a);
    return 0;
}