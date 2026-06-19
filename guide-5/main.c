#define _GNU_SOURCE
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <linux/unistd.h>
#include <linux/kernel.h>
#include <linux/types.h>
#include <sys/syscall.h>
#include <pthread.h>

#define gettid() syscall(__NR_gettid)

#define SCHED_DEADLINE 6

/* XXX use the proper syscall numbers */
#ifdef __x86_64__
#define __NR_sched_setattr 314
#define __NR_sched_getattr 315
#endif

#ifdef __i386__
#define __NR_sched_setattr 351
#define __NR_sched_getattr 352
#endif

#ifdef __arm__
#define __NR_sched_setattr 380
#define __NR_sched_getattr 381
#endif

static volatile int done;

struct sched_attr
{
    __u32 size;

    __u32 sched_policy;
    __u64 sched_flags;

    /* SCHED_NORMAL, SCHED_BATCH */
    __s32 sched_nice;

    /* SCHED_FIFO, SCHED_RR */
    __u32 sched_priority;

    /* SCHED_DEADLINE (nsec) */
    __u64 sched_runtime;
    __u64 sched_deadline;
    __u64 sched_period;
};

int sched_setattr(pid_t pid,
                  const struct sched_attr *attr,
                  unsigned int flags)
{
    return syscall(__NR_sched_setattr, pid, attr, flags);
}

int sched_getattr(pid_t pid,
                  struct sched_attr *attr,
                  unsigned int size,
                  unsigned int flags)
{
    return syscall(__NR_sched_getattr, pid, attr, size, flags);
}

typedef struct
{
    int taskNum;
    int T;
    int C;
    int D;
} taskParams;

void *run_deadline(void *data)
{
    pthread_t self = pthread_self();
    cpu_set_t cpuset;
    taskParams *parameters = (taskParams *)data;

    // Pin threads to CPU 0
    // CPU_ZERO(&cpuset);
    // CPU_SET(0, &cpuset);
    // pthread_setaffinity_np(self, sizeof(cpu_set_t), &cpuset);

    struct sched_attr attr;
    int x = 0;
    int ret;
    unsigned int flags = 0;

    printf("deadline thread started [%ld]\n", gettid());

    attr.size = sizeof(attr);
    attr.sched_flags = 0;
    attr.sched_nice = 0;
    attr.sched_priority = 0;

    /* This creates a 10ms/30ms reservation */
    attr.sched_policy = SCHED_DEADLINE;
    attr.sched_runtime = parameters->C * 1000 * 1000;
    attr.sched_period = attr.sched_deadline = parameters->T * 1000 * 1000;

    ret = sched_setattr(0, &attr, flags);
    if (ret < 0)
    {
        done = 0;
        perror("sched_setattr");
        exit(-1);
    }

    while (!done)
    {
        x++;
    }

    printf("deadline thread dies [%ld]\n", gettid());
    return NULL;
}

int main(int argc, char **argv)
{
    pthread_t t1, t2, t3;

    taskParams pT1, pT2, pT3;

    pT1.taskNum = 1;
    pT1.C = 10;
    pT1.T = 40;
    pT1.D = 40;
    pT2.taskNum = 2;
    pT2.C = 20;
    pT2.T = 60;
    pT2.D = 60;
    pT3.taskNum = 3;
    pT3.C = 20;
    pT3.T = 80;
    pT3.D = 80;

    printf("main thread [%ld]\n", gettid());

    pthread_create(&t1, NULL, run_deadline, &pT1);
    pthread_create(&t2, NULL, run_deadline, &pT2);
    pthread_create(&t3, NULL, run_deadline, &pT3);

    sleep(25);

    done = 1;
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);

    printf("main dies [%ld]\n", gettid());
    return 0;
}