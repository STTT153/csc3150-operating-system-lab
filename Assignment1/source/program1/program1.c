#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <signal.h>
const char* signame(int sig) {
    switch (sig) {
        case SIGINT:  return "SIGINT";
        case SIGKILL: return "SIGKILL";
        case SIGSEGV: return "SIGSEGV";
        case SIGTERM: return "SIGTERM";
        case SIGABRT: return "SIGABRT";
        case SIGFPE:  return "SIGFPE";
        case SIGILL:  return "SIGILL";
        case SIGQUIT: return "SIGQUIT";
        case SIGSTOP: return "SIGSTOP";
        case SIGTSTP: return "SIGTSTP";
        case SIGCONT: return "SIGCONT";
        case SIGCHLD: return "SIGCHLD";
		case SIGALRM: return "SIGALRM";
		case SIGBUS: return "SIGBUS";
		case SIGHUP: return "SIGHUP";
		case SIGTRAP: return "SIGTRAP";
        default: return "UNKNOWN";
    }
}

int main(int argc, char *argv[]){

	/* fork a child process */
	printf("Process start to fork \n");
	pid_t pid = fork();
	int state;

	if (pid == -1){
		perror("error");
        exit(1);
	}else{
		if (pid == 0){
			printf("I'm the Child Process, my pid = %d \n Child process start to execute test program: \n", getpid());
			
			/* execute test program */ 
			//printf("Child process start to execute test program:");
			char *arg[argc];
			for (int i = 0; i < argc - 1; i++) {
				arg[i] = argv[i + 1];
			};
			arg[argc - 1] = NULL;

			execve(arg[0], arg, NULL);
		}else{
			printf("I'm the Parent Process, my pid = %d \n", getpid());
			/* wait for child process terminates */
			waitpid(pid, &state, WUNTRACED); 

			/* check child process'  termination status */
			printf("Parent process receives SIGCHLD signal\n");
			if(WIFEXITED(state)){
				printf("Normal termination with EXIT STATUS = 0\n");
			}else if (WIFSTOPPED(state)){
				int sig = WSTOPSIG(state);
				printf("child process get %s signal \n", signame(sig));
			}else if (WIFSIGNALED(state)){
				int sig = WTERMSIG(state);
				printf("child process get %s signal \n", signame(sig));
			}
		}
	}
}
