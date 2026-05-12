#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>

int main() {
    int pipefd[2];
    pid_t child1, child2;

    char *cmd1[] = {"ls", "-lsa", NULL};
    char *cmd2[] = {"tail", "-n", "3", NULL};

    //Create a pipe
    if (pipe(pipefd) == -1) {
        perror("pipe failed");
        exit(1);
    }

    /* Parent debug: before forking child1 */
    fprintf(stderr, "(parent_process>forking…)\n");

    /* 2) Fork first child */
    child1 = fork();
    if (child1 == -1) {
        perror("fork failed");
        exit(1);
    }

    if (child1 == 0) {
        fprintf(stderr, "(child1>redirecting stdout to the write end of the pipe…)\n");
        close(STDOUT_FILENO);
        dup(pipefd[1]);
        if (dup(pipefd[1]) == -1) {
            perror("dup failed");
            exit(1);
        }
        close(pipefd[1]);
        close(pipefd[0]);

        fprintf(stderr, "(child1>going to execute cmd: ls -lsa)\n");
        execvp(cmd1[0], cmd1);

        perror("execvp failed");
        _exit(1);

    }

    fprintf(stderr, "(parent_process>created process with id: %d)\n", child1);
    fprintf(stderr, "(parent_process>closing the write end of the pipe…)\n");
    close(pipefd[1]);

    fprintf(stderr, "(parent_process>forking…)\n");

    child2 = fork();
    if (child2 == -1) {
        perror("fork failed");
        exit(1);
    }
    if (child2 == 0) {
        fprintf(stderr, "(child2>redirecting stdin to the read end of the pipe…)\n");
        close(STDIN_FILENO);
        dup(pipefd[0]);
        if (dup(pipefd[0]) == -1) {
            perror("dup failed");
            exit(1);
        }
        close(pipefd[0]);

        fprintf(stderr, "(child2>going to execute cmd: tail -n 3)\n");
        execvp(cmd2[0], cmd2);

        perror("execvp failed");
        _exit(1);
    }
    fprintf(stderr, "(parent_process>created process with id: %d)\n", child2);
    fprintf(stderr, "(parent_process>closing the read end of the pipe…)\n");
    close(pipefd[0]);

    fprintf(stderr, "(parent_process>waiting for child processes to terminate…)\n");
    waitpid(child1, NULL, 0);
    waitpid(child2, NULL, 0);

    fprintf(stderr, "(parent_process>exiting…)\n");
    return 0;
}
