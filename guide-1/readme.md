## Guide 1

### Changing scheduling mode

#### Program 1

* Create a program that uses the `sched_setscheduler()` function to change the scheduling policy of the current process to SCHED_FIFO. Compile the program and run it on the Raspberry Pi. Use a program such as top or htop to analyze the process tree.

```c
#include <sched.h>
#include <unistd.h>

int main(int argc){
    pid_t pid = getpid();

    struct sched_param param;
    param.sched_priority = 15;

    if(sched_setscheduler(pid, SCHED_FIFO, &param) == -1){
        perror("The output of sched_setscheduler was -1");
        return -1;
    }

    for(int i=0; i<15; i++) {
        printf("Printed number: %i\n", i);
        sleep(2);
    }

    return 0;
}
```

#### Program 2

* Modify the program so that the priority can be specified in the command line.
For example, if you want the process to have priority 15, the program should be executed as follows:

```bash
./exercise 15
```

* Do not forget to check that the specified priority is valid:
  * (i) it is a numeric value, and
  * (ii) it falls within the minimum and maximum values allowed for the **SCHED_FIFO** scheduler.

```c
#include <sched.h>
#include <unistd.h>

int main(int argc, char **argv){

    if (argc < 2) return -1;
    pid_t pid = getpid();

    struct sched_param param;
    param.sched_priority = atoi(argv[1]);

    if(sched_setscheduler(pid, SCHED_FIFO, &param) == -1){
        perror("The output of sched_setscheduler was -1");
        return -1;
    }

    for(int i=0; i<15; i++) {
        printf("Printed number: %i\n", i);
        sleep(2);
    }

    return 0;
}
```

### Set the affinity to the execution cores

Linux has a POSIX extension that allows defining the set of processors on which a process can run. For this, the system call sched_setaffinity() is used, which requires as arguments:

* (i) the process PID,
* (ii) the size of the bitmask representing the set of processors, and
* (iii) the address where the bitmask is stored in memory.

Analyze the following program, which is provided as an example in the sched_setaffinity(2) manual page.

```c
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define errExit(msg) do { perror(msg); exit(EXIT_FAILURE); } while (0)

int main(int argc, char *argv[]) {
    cpu_set_t set;
    int parentCPU, childCPU;
    int nloops;

    if (argc != 4) {
        fprintf(stderr, "Usage: %s parent-cpu child-cpu num-loops\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    parentCPU = atoi(argv[1]);
    childCPU  = atoi(argv[2]);
    nloops    = atoi(argv[3]);

    CPU_ZERO(&set);

    switch (fork()) {
        case -1:  
            errExit("fork");

        case 0:   
            CPU_SET(childCPU, &set);

            if (sched_setaffinity(getpid(), sizeof(set), &set) == -1)
                errExit("sched_setaffinity");

            for (int j = 0; j < nloops; j++)
                getppid();  

            exit(EXIT_SUCCESS);

        default:  
            CPU_SET(parentCPU, &set);

            if (sched_setaffinity(getpid(), sizeof(set), &set) == -1)
                errExit("sched_setaffinity");

            for (int j = 0; j < nloops; j++)
                getppid();  

            wait(NULL); 
            exit(EXIT_SUCCESS);
    }
}
```

* This program shows how to set CPU affinity for both a parent and a child process. It takes three arguments: the CPU core where the parent should run, the CPU core for the child, and the number of loop iterations.
* After the fork, the child is pinned to its assigned CPU and the parent is pinned to its own. Both processes then run a simple loop calling `getppid()` just to burn CPU time, and in the end the parent waits for the child to finish.
* This program controls exactly which cores the processes run on and allowing us to observe their behavior, for example using tools like `htop`.

* **Resultado:**
