#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>     
#include <string.h>     
#include <sys/types.h>  
#include <sys/wait.h>   

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <message>\n", argv[0]);
        return 1;
    }

    char *msg = argv[1];
    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("pipe failed");
        return 1;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork failed");

        close(pipefd[0]);
        close(pipefd[1]);
        return 1;
    }

    if (pid == 0) {

        close(pipefd[0]);

        size_t len = strlen(msg);

        if (write(pipefd[1], msg, len) == -1) {
            perror("write failed");
            close(pipefd[1]);
            _exit(1);
        }

        close(pipefd[1]);
        _exit(0);
    } else {

        close(pipefd[1]);

        char buffer[1024];
        ssize_t bytesRead;

        while ((bytesRead = read(pipefd[0], buffer, sizeof(buffer) - 1)) > 0) {
            buffer[bytesRead] = '\0';   
            printf("%s", buffer);
        }

        if (bytesRead == -1) {
            perror("read failed");
            close(pipefd[0]);
            waitpid(pid, NULL, 0);
            return 1;
        }

        close(pipefd[0]);

        waitpid(pid, NULL, 0);

        printf("\n");
        return 0;
    }
}