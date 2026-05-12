#include <stdio.h>          
#include <stdlib.h>         
#include <string.h>         
#include <unistd.h>        
#include <linux/limits.h> 
#include "LineParser.h"     
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>   
#include <sys/stat.h>


#define MAX_LINE 2048

void execute(cmdLine *pCmdLine, int debugMode) {
    if (strcmp(pCmdLine->arguments[0], "quit") == 0) {
        freeCmdLines(pCmdLine);
        exit(0); 
    }
    if (strcmp(pCmdLine->arguments[0], "cd") == 0) {
        if (pCmdLine->argCount < 2) {
            fprintf(stderr, "cd: missing argument\n");
        } else {
            if (chdir(pCmdLine->arguments[1]) == -1) {
                perror("cd failed");
            }
        }
    
        freeCmdLines(pCmdLine);
        return;
    }
    char *cmd = pCmdLine->arguments[0];

    if (strcmp(cmd, "zzzz") == 0 ||
        strcmp(cmd, "kuku") == 0 ||
        strcmp(cmd, "blast") == 0)
    {
        if (pCmdLine->argCount < 2) {
            fprintf(stderr, "%s: missing pid\n", cmd);
            freeCmdLines(pCmdLine);
            return;
        }

        int pid = atoi(pCmdLine->arguments[1]);

        int sig;
        if (strcmp(cmd, "zzzz") == 0)  sig = SIGSTOP;
        if (strcmp(cmd, "kuku") == 0)  sig = SIGCONT;
        if (strcmp(cmd, "blast") == 0) sig = SIGINT;

        if (kill(pid, sig) == -1) {
            perror("kill failed");
        }

        freeCmdLines(pCmdLine);
        return;
    }


    pid_t pid = fork();

    if (pid == -1) {
        perror("fork failed");
        freeCmdLines(pCmdLine);
        exit(1);
    }

    if (pid == 0) {
        if (pCmdLine->inputRedirect != NULL) {
            int fd = open(pCmdLine->inputRedirect, O_RDONLY);
            if (fd < 0) {
                perror("open for input failed");
                _exit(1);
            }
            dup2(fd, 0);
            close(fd);
        }


        if (pCmdLine->outputRedirect != NULL) {
            int fd = open(pCmdLine->outputRedirect,
                        O_WRONLY | O_CREAT | O_TRUNC,
                        0666);
            if (fd < 0) {
                perror("open for output failed");
                _exit(1);
            }
            dup2(fd, 1);
            close(fd);
        }
       
        if (execvp(pCmdLine->arguments[0], pCmdLine->arguments) == -1) {
            perror("execvp failed");
            freeCmdLines(pCmdLine); 
            _exit(1);               
        }
    }

    else {

        if (debugMode) {
            fprintf(stderr, "PID: %d\n", pid);
            fprintf(stderr, "Executing command: %s\n", pCmdLine->arguments[0]);
        }
        if (pCmdLine->blocking) {   
            waitpid(pid, NULL, 0);
        }

        freeCmdLines(pCmdLine);
    }

}

int main(int argc, char **argv) {
    char cwd[PATH_MAX];
    char input[MAX_LINE];
    int debugMode = 0;

    if (argc > 1 && strcmp(argv[1], "-d") == 0) {
        debugMode = 1;
    }

    while (1) {
       
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s> ", cwd);
        } else {
            perror("getcwd failed");
            printf("> ");
        }
        fflush(stdout);

         
        if (fgets(input, MAX_LINE, stdin) == NULL) {
            printf("\n");
            break;
        }

        if (strcmp(input, "\n") == 0) {
            continue;
        }

        cmdLine *pCmdLine = parseCmdLines(input);
        if (pCmdLine == NULL) {
            continue; 
        }
        execute(pCmdLine, debugMode);
    }

    return 0;
}

