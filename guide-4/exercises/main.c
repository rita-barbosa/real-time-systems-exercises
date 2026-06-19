#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sched.h>

#define NUM_TASKS 3

typedef struct
{
    int id;
    int period_ms;
    long exec_time_ns;
    int priority;
} task_info;

void *do_something(void *arg)
{
    task_info *param = (task_info *)arg;
    struct timespec exec_time;
    exec_time.tv_sec = 0;
    exec_time.tv_nsec = param->exec_time_ns;
    int iterations = 10;

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (int i = 0; i < iterations; i++)
    {
        struct timespec start, now;
        clock_gettime(CLOCK_MONOTONIC, &start);
        do
        {
            clock_gettime(CLOCK_MONOTONIC, &now);
        } while ((now.tv_sec - start.tv_sec) * 1e9 + (now.tv_nsec - start.tv_nsec) < param->exec_time_ns);

        next.tv_nsec += param->period_ms * 1000000;
        if (next.tv_nsec >= 1000000000)
        {
            next.tv_sec += next.tv_nsec / 1000000000;
            next.tv_nsec %= 1000000000;
        }

        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
    }

    return NULL;
}

int main()
{
    pthread_t tasks[NUM_TASKS];
    pthread_attr_t attr;
    struct sched_param schedParam;

    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);

    task_info params[NUM_TASKS] = {
        {1, 60, 21 * 1000000, 1},
        {2, 40, 10 * 1000000, 2},
        {3, 30, 10 * 1000000, 3}};

    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(2, &cpuset);

    for (int i = 0; i < NUM_TASKS; i++)
    {
        schedParam.sched_priority = params[i].priority;
        pthread_attr_setschedparam(&attr, &schedParam);
        if (pthread_create(&tasks[i], &attr, do_something, &params[i]) != 0)
        {
            perror("Error creating thread");
            exit(1);
        }
        else
        {
            printf("[Main] Created Task %d with priority %d\n",
                   params[i].id, params[i].priority);
        }

        pthread_setaffinity_np(tasks[i], sizeof(cpu_set_t), &cpuset);
    }

    for (int i = 0; i < NUM_TASKS; i++)
        pthread_join(tasks[i], NULL);

    return 0;
}