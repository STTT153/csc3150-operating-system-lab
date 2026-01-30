#include <linux/module.h>
#include <linux/sched.h>
#include <linux/pid.h>
#include <linux/kthread.h>
#include <linux/kernel.h>
#include <linux/err.h>
#include <linux/slab.h>
#include <linux/printk.h>
#include <linux/jiffies.h>
#include <linux/kmod.h>
#include <linux/fs.h>

MODULE_LICENSE("GPL");
struct task_struct *task;

struct wait_opts {
	enum pid_type wo_type;
	int wo_flags;
	struct pid *wo_pid;

	struct waitid_info *wo_info;
	int wo_stat;
	struct rusage *wo_rusage;

	wait_queue_entry_t child_wait;
	int notask_error;
};

extern struct filename *getname_kernel(const char *filename);
extern pid_t kernel_clone(struct kernel_clone_args *args);
extern int do_execve(struct filename *filename,
		     const char __user *const __user *__argv,
		     const char __user *const __user *__envp);
extern long do_wait(struct wait_opts *wo);

int my_fork(void *argc);
int my_exec(void);
void my_wait(pid_t pid);

//implement fork function
int my_fork(void *argc)
{
	pid_t parent_pid = current->pid;
	pid_t child_pid;

	//set default sigaction for current process
	int i;

	struct kernel_clone_args kargs = { .flags = SIGCHLD,
					   .exit_signal = SIGCHLD,
					   .child_tid = NULL,
					   .parent_tid = NULL,
					   .stack = (unsigned long)&my_exec,
					   .stack_size = 0,
					   .tls = 0 };

	struct k_sigaction *k_action = &current->sighand->action[0];
	for (i = 0; i < _NSIG; i++) {
		k_action->sa.sa_handler = SIG_DFL;
		k_action->sa.sa_flags = 0;
		k_action->sa.sa_restorer = NULL;
		sigemptyset(&k_action->sa.sa_mask);
		k_action++;
	}

	/* fork a process using kernel_clone or kernel_thread */

	child_pid = kernel_clone(&kargs);
	printk("[program2] : The child process has pid = %d\n", child_pid);

	/* wait until child process terminates */
	printk("[program2] : This is the parent process, has pid = %d\n",parent_pid);

	my_wait(child_pid);

	return 0;
}

int my_exec(void)
{
    const char *path = "/tmp/test";
    struct filename *file_name = getname_kernel(path);
    int result;

    result = do_execve(file_name, NULL, NULL);
    
    if (result < 0) {
        printk("[program2] : do_execve failed with return value %d\n", result);
        do_exit(-result);
    }

    return 0;
}

void my_wait(pid_t pid)
{
	int status;
	int a;
	//int is_normal = 0;
	struct wait_opts wo;
	struct pid *wo_pid = NULL;
	enum pid_type type;
	type = PIDTYPE_PID;
	wo_pid = find_get_pid(pid);

	wo.wo_type = type;
	wo.wo_pid = wo_pid;
	wo.wo_flags = WEXITED;
	wo.wo_info = NULL;
	wo.wo_stat = status;
	wo.wo_rusage = NULL;

	a = do_wait(&wo);

    printk("[program2] : get SIGABRT signal\n");
    printk("[program2] : child process terminated\n");
    printk("[program2] : The return signal is %d\n", ((wo.wo_stat) & 0x7f));

	put_pid(wo_pid);

	return;
}

static int __init program2_init(void)
{
    printk ("program2] : module_init");
	printk("[program2] : module_init create kthread start\n");

	/* create a kernel thread to run my_fork */
	task = kthread_create(&my_fork, NULL, "MyThread");

	if (IS_ERR(task)) {
		printk("[program2] : module_init kthread failed\n");
	}else{
		printk("[program2] : module_init kthread start\n");
		wake_up_process(task);
	}

	return 0;
}

static void __exit program2_exit(void)
{
	printk("[program2] : module_exit\n");
}

module_init(program2_init);
module_exit(program2_exit);