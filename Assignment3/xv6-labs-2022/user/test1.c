#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"
#include <stdarg.h>

#define TYPE_CPU_INTENSIVE 0
#define TYPE_IO_INTENSIVE 1
#define TYPE_MIXED 2

void busy_wait(int ticks) {
    volatile int i =0;
    while (i<ticks) {
        i++;
    }
}

void cpu_worker(int id, int duration) {
    int pid = getpid();
    int work_units = duration / 100;
    
    printf("[START] PID %d (CPU Worker %d) started - will do %d work units\n", 
                  pid, id, work_units);
    
    for (int i = 0; i < work_units; i++) {
        busy_wait(100*work_units); 
        if (i % 100 == 0) {
            printf("[OBSERVE] PID %d completed %d/%d work units\n", 
                          pid, i, work_units);
        }
    }
    
    printf("[Finish] PID %d (CPU Worker %d) completed all %d work units\n", 
                  pid, id, work_units);
    exit(0);
}

void io_worker(int id, int duration) {
    int pid = getpid();
    int io_operations = duration / 200;
    
    printf("[TEST] PID %d (IO Worker %d) started - will do %d IO operations\n", 
                  pid, id, io_operations);
    
    for (int i = 0; i < io_operations; i++) {
        busy_wait(50);   
        printf("[OBSERVE] PID %d completed CPU operation %d/%d\n", 
                      pid, i + 1, io_operations);
        sleep(1);        
        printf("[OBSERVE] PID %d completed IO operation %d/%d\n", 
                      pid, i + 1, io_operations);
    }
    
    printf("[TEST] PID %d (IO Worker %d) completed all %d IO operations\n", 
                  pid, id, io_operations);
    exit(0);
}


void mixed_worker(int id, int duration) {
    int pid = getpid();
    int cycles = duration / 300;
    
    printf("[TEST] PID %d (Mixed Worker %d) started - will do %d cycles\n", 
                  pid, id, cycles);
    
    for (int i = 0; i < cycles; i++) {
        busy_wait(5000000);
        sleep(8);
        busy_wait(50000);
        printf("[OBSERVE] PID %d (Mixed Worker %d) completed %d cycles\n", 
                      pid, id, i + 1);
    }
    printf("[TEST] PID %d (Mixed Worker %d) completed all %d cycles\n", 
                  pid, id, cycles);
    exit(0);
}

int main(int argc, char *argv[]) {

    
    printf("\n");
    printf("===============================================\n");
    printf("=        MLFQ Scheduler Test Program         =\n");
    printf("=        Testing SECH under MLFQ            =\n");
    printf("===============================================\n");
    printf("===============================================\n\n");
    
        printf("[TEST] Starting basic MLFQ test with mixed workloads\n");
        //if (fork() == 0) cpu_worker(1, 200000);    
        //if (fork() == 0) io_worker(1, 2000);      
        //if (fork() == 0) cpu_worker(2, 250000); 
        if (fork() == 0) mixed_worker(1, 180000);    
        //if (fork() == 0) io_worker(2, 2200);     
    int children = 0;
    children = 1;

    
    printf("[TEST] Waiting for %d child processes to complete...\n", children);
    
    int completed = 0;
    while (completed < children) {
        int status;
        int pid = wait(&status);
        if (pid > 0) {
            printf("[TEST] Child PID %d exited with status %d\n", pid, status);
            completed++;
        }
    }
    
    printf("\n");
    printf("===============================================\n");
    printf("=           Processes completed: %d          =\n", completed);
    printf("===============================================\n\n");
    exit(0);
}