#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <signal.h>

static const char *sig_to_name(int sig) {
    switch (sig) {
        case SIGABRT: return "SIGABRT";
        case SIGALRM: return "SIGALRM";
        case SIGFPE:  return "SIGFPE";
        case SIGHUP:  return "SIGHUP";
        case SIGILL:  return "SIGILL";
        case SIGINT:  return "SIGINT";
        case SIGKILL: return "SIGKILL";
        case SIGPIPE: return "SIGPIPE";
        case SIGQUIT: return "SIGQUIT";
        case SIGSEGV: return "SIGSEGV";
        case SIGSTOP: return "SIGSTOP";
        case SIGTERM: return "SIGTERM";
        case SIGTSTP: return "SIGTSTP";
        case SIGUSR1: return "SIGUSR1";
        case SIGUSR2: return "SIGUSR2";
#ifdef SIGBUS
        case SIGBUS:  return "SIGBUS";
#endif
#ifdef SIGTRAP
        case SIGTRAP: return "SIGTRAP";
#endif
        default: return NULL;
    }
}


int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <test-program-path> [args...]\n", argv[0]);
        return 1;
    }

    printf("Process start to fork\n");

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        printf("I'm the Child Process, my pid = %d\n", (int)getpid());
        printf("Child process start to execute test program:\n");

        execvp(argv[1], &argv[1]);

        fprintf(stderr, "exec failed (%s): %s\n", argv[1], strerror(errno));
        _exit(127);
    } else {

        printf("I'm the Parent Process, my pid = %d\n", (int)getpid());

        int status;
        pid_t w = waitpid(pid, &status, 0);
        if (w == -1) {
            perror("waitpid");
            return 1;
        }

        printf("\nParent process receives SIGCHLD signal\n");

        if (WIFEXITED(status)) {
            int exit_status = WEXITSTATUS(status);
            printf("Normal termination with EXIT STATUS = %d\n", exit_status);
        } else if (WIFSIGNALED(status)) {
            int sig = WTERMSIG(status);
            const char *name = sig_to_name(sig);
            if (name)
                printf("child process get %s signal\n", name);
            else
                printf("child process get signal %d\n", sig);

#ifdef WCOREDUMP
            if (WCOREDUMP(status))
                printf(" (core dumped)\n");
#endif
        } else if (WIFSTOPPED(status)) {
            int sig = WSTOPSIG(status);
            const char *name = sig_to_name(sig);
            if (name)
                printf("child process get %s signal\n", name);
            else
                printf("child process stopped by signal %d\n", sig);
        } else {
            printf("Unknown child status (raw=0x%x)\n", status);
        }
    }

    return 0;
}
