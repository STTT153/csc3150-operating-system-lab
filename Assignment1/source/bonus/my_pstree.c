#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <unistd.h>
#include <pwd.h>
#include <sys/types.h>

#define MAX_PROC 32768

typedef struct proc {
    int pid;
    int ppid;
    uid_t uid;
    char name[256];
    char cmdline[512];
} PROC;

static PROC procs[MAX_PROC];
static int proc_count = 0;

int show_pid = 0;
int show_args = 0;
int sort_by_pid = 0;
uid_t filter_uid = (uid_t)-1;
int show_parent_chain = 0;
int target_pid = 1;

void read_proc_info() {
    DIR *dir = opendir("/proc");
    if (!dir) {
        perror("opendir /proc");
        exit(1);
    }

    struct dirent *entry;
    while ((entry = readdir(dir))) {
        if (!isdigit(entry->d_name[0]))
            continue;

        int pid = atoi(entry->d_name);
        char path[256];
        snprintf(path, sizeof(path), "/proc/%d/stat", pid);

        FILE *f = fopen(path, "r");
        if (!f)
            continue;

        int ppid;
        char comm[256];
        char state;
        if (fscanf(f, "%d (%255[^)]) %c %d", &pid, comm, &state, &ppid) != 4) {
            fclose(f);
            continue;
        }
        fclose(f);

        snprintf(path, sizeof(path), "/proc/%d/status", pid);
        f = fopen(path, "r");
        uid_t uid = 0;
        if (f) {
            char line[256];
            while (fgets(line, sizeof(line), f)) {
                if (strncmp(line, "Uid:", 4) == 0) {
                    sscanf(line, "Uid:\t%u", &uid);
                    break;
                }
            }
            fclose(f);
        }

        if (filter_uid != (uid_t)-1 && uid != filter_uid)
            continue;

        snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);
        f = fopen(path, "r");
        char cmdline[512] = "";
        if (f) {
            fread(cmdline, 1, sizeof(cmdline) - 1, f);
            fclose(f);
        }
        for (int i = 0; cmdline[i]; i++)
            if (cmdline[i] == '\0') cmdline[i] = ' ';

        procs[proc_count].pid = pid;
        procs[proc_count].ppid = ppid;
        procs[proc_count].uid = uid;
        strncpy(procs[proc_count].name, comm, sizeof(procs[proc_count].name));
        strncpy(procs[proc_count].cmdline, cmdline, sizeof(procs[proc_count].cmdline));
        proc_count++;
    }
    closedir(dir);
}

int cmp_pid(const void *a, const void *b) {
    return ((PROC *)a)->pid - ((PROC *)b)->pid;
}

void print_parent_chain(int pid) {
    int found = 0;
    for (int i = 0; i < proc_count; i++) {
        if (procs[i].pid == pid) {
            found = 1;
            if (procs[i].pid != 1)
                print_parent_chain(procs[i].ppid);
            printf("%s(%d)\n", procs[i].name, procs[i].pid);
            break;
        }
    }
    if (!found && pid != 1)
        printf("[Unknown parent of %d]\n", pid);
}

void print_tree(int ppid, int level) {
    for (int i = 0; i < proc_count; i++) {
        if (procs[i].ppid == ppid) {
            for (int j = 0; j < level; j++)
                printf("  ");

            printf("%s", procs[i].name);
            if (show_pid)
                printf("(%d)", procs[i].pid);
            if (show_args && strlen(procs[i].cmdline) > 0)
                printf(" - %s", procs[i].cmdline);
            printf("\n");

            print_tree(procs[i].pid, level + 1);
        }
    }
}

int main(int argc, char *argv[]) {
    int opt;
    while ((opt = getopt(argc, argv, "panu:s:")) != -1) {
        switch (opt) {
        case 'p': show_pid = 1; break;
        case 'a': show_args = 1; break;
        case 'n': sort_by_pid = 1; break;
        case 'u': {
            struct passwd *pw = getpwnam(optarg);
            if (!pw) {
                fprintf(stderr, "No such user: %s\n", optarg);
                return 1;
            }
            filter_uid = pw->pw_uid;
            break;
        }
        case 's': show_parent_chain = 1; target_pid = atoi(optarg); break;
        default:
            fprintf(stderr, "Usage: %s [-p] [-a] [-n] [-u user] [-s pid]\n", argv[0]);
            return 1;
        }
    }

    read_proc_info();
    if (sort_by_pid)
        qsort(procs, proc_count, sizeof(PROC), cmp_pid);

    if (show_parent_chain)
        print_parent_chain(target_pid);
    else
        print_tree(1, 0);

    return 0;
}
