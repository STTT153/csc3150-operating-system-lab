#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

void write_log(const char* message) {
    FILE* log_file = fopen("/tmp/user_program.log", "a");
    if (log_file == NULL) {
        return;
    }
    
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char timestamp[20];
    strftime(timestamp, 20, "%Y-%m-%d %H:%M:%S", tm_info);
    
    fprintf(log_file, "[%s] [PID:%d] %s\n", timestamp, getpid(), message);
    fclose(log_file);
    
    // 同时输出到标准输出（可选）
    printf("[%s] [PID:%d] %s\n", timestamp, getpid(), message);
}

int main(int argc, char* argv[]) {
    int i = 0;

    write_log("--------USER PROGRAM--------");
    write_log("Process started");
    
    write_log("About to raise SIGBUS signal");
    
    raise(SIGBUS);
    
    write_log("After SIGBUS - this line may not be reached");
    sleep(5);
    write_log("user process success!!");
    write_log("--------USER PROGRAM--------");
    
    return 0;
}