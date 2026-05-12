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
#include <signal.h>
#include <errno.h>

#define MAX_LINE 2048
#define TERMINATED  -1
#define RUNNING 1
#define SUSPENDED 0
#define HISTLEN 10
static char *history[HISTLEN] = {0};
static int hist_start = 0;   
static int hist_size  = 0;   

typedef struct process {
    cmdLine *cmd;           
    pid_t pid;             
    int status;            
    struct process *next;  
} process;
process *process_list = NULL;

void addProcess(process **process_list, cmdLine *cmd, pid_t pid) {
    process *p = (process*)malloc(sizeof(process));
    if (!p) { perror("malloc"); return; }

    p->cmd = cmd;          
    p->pid = pid;
    p->status = RUNNING;
    p->next = *process_list;
    *process_list = p;
}

void freeProcessList(process *process_list) {
    process *p = process_list;
    while (p) {
        process *next = p->next;
        freeCmdLines(p->cmd);   
        free(p);
        p = next;
    }
}

static const char* statusStr(int st) {
    if (st == RUNNING) return "Running";
    if (st == SUSPENDED) return "Suspended";
    return "Terminated";
}

static void printCmd(cmdLine *c) {
    for (int i=0; i<c->argCount; i++) {
        printf("%s%s", c->arguments[i], (i==c->argCount-1) ? "" : " ");
    }
}
void updateProcessList(process **process_list);
void updateProcessStatus(process *process_list, int pid, int status);

void printProcessList(process **process_list) {
    updateProcessList(process_list);

    printf("PID\t\tCommand\t\tSTATUS\n");

    process *curr = *process_list;
    process *prev = NULL;

    while (curr) {
        printf("%d\t\t", curr->pid);
        printCmd(curr->cmd);
        printf("\t\t%s\n", statusStr(curr->status));

        if (curr->status == TERMINATED) {
            process *toDelete = curr;
            if (prev == NULL) {
                *process_list = curr->next;
                curr = *process_list;
            } else {
                prev->next = curr->next;
                curr = prev->next;
            }
            freeCmdLines(toDelete->cmd);
            free(toDelete);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}

void updateProcessStatus(process *process_list, int pid, int status) {
    while (process_list) {
        if (process_list->pid == pid) {
            process_list->status = status;
            return;
        }
        process_list = process_list->next;
    }
}
void updateProcessList(process **process_list) {
    int status;
    pid_t pid;
    process *p = *process_list;

    while (p) {
        pid = waitpid(p->pid, &status, WNOHANG | WUNTRACED | WCONTINUED);
        if (pid > 0) {
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                updateProcessStatus(*process_list, p->pid, TERMINATED);
            } else if (WIFSTOPPED(status)) {
                updateProcessStatus(*process_list, p->pid, SUSPENDED);
            } else if (WIFCONTINUED(status)) {
                updateProcessStatus(*process_list, p->pid, RUNNING);
            }
        }
        if (pid == -1 && errno == ECHILD) {
            updateProcessStatus(*process_list, p->pid, TERMINATED);
        }
        p = p->next;
    }
}
void addHistory(const char *line) {
    int idx;

    if (hist_size == HISTLEN) {
        free(history[hist_start]);
        history[hist_start] = NULL;
        hist_start = (hist_start + 1) % HISTLEN;
        hist_size--;
    }

    idx = (hist_start + hist_size) % HISTLEN;  
    history[idx] = strdup(line);               
    if (!history[idx]) { perror("strdup"); return; }
    hist_size++;
}
void printHistory() {
    for (int i = 0; i < hist_size; i++) {
        int idx = (hist_start + i) % HISTLEN;
        printf("%d %s", i, history[idx]);  
        if (history[idx][strlen(history[idx]) - 1] != '\n')
            printf("\n");
    }
}
const char* getHistoryByIndex(int i) {
    if (i < 0 || i >= hist_size) return NULL;
    return history[(hist_start + i) % HISTLEN];
}

const char* getLastHistory() {
    if (hist_size == 0) return NULL;
    return history[(hist_start + hist_size - 1) % HISTLEN];
}
void freeHistory() {
    for (int i = 0; i < hist_size; i++) {
        int idx = (hist_start + i) % HISTLEN;
        free(history[idx]);
        history[idx] = NULL;
    }
    hist_start = 0;
    hist_size = 0;
}

void executePipe(cmdLine *left, int debugMode) {
    cmdLine *right = left->next;
    int pipefd[2];
    pid_t pid1, pid2;

    if (left->outputRedirect != NULL) {
        fprintf(stderr, "Error: output redirection on left side of pipe is not allowed.\n");
        freeCmdLines(left);
        return;
    }
    if (right->inputRedirect != NULL) {
        fprintf(stderr, "Error: input redirection on right side of pipe is not allowed.\n");
        freeCmdLines(left);
        return;
    }

    if (pipe(pipefd) == -1) {
        perror("pipe failed");
        freeCmdLines(left);
        return;
    }

    pid1 = fork();
    if (pid1 == -1) {
        perror("fork failed");
        close(pipefd[0]);
        close(pipefd[1]);
        freeCmdLines(left);
        return;
    }

    if (pid1 == 0) {
        if (left->inputRedirect != NULL) {
            int fd = open(left->inputRedirect, O_RDONLY);
            if (fd < 0) { perror("open input failed"); _exit(1); }
            dup2(fd, STDIN_FILENO);
            close(fd);
        }

        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);

        execvp(left->arguments[0], left->arguments);
        perror("execvp failed (left)");
        _exit(1);
    }

    pid2 = fork();
    if (pid2 == -1) {
        perror("fork failed");
        close(pipefd[0]);
        close(pipefd[1]);
        waitpid(pid1, NULL, 0);
        freeCmdLines(left);
        return;
    }

    if (pid2 == 0) {
        if (right->outputRedirect != NULL) {
            int fd = open(right->outputRedirect, O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (fd < 0) { perror("open output failed"); _exit(1); }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }

        dup2(pipefd[0], STDIN_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);

        execvp(right->arguments[0], right->arguments);
        perror("execvp failed (right)");
        _exit(1);
    }

    close(pipefd[0]);
    close(pipefd[1]);
    left->next = NULL; 
    addProcess(&process_list, left, pid1);
    addProcess(&process_list, right, pid2);

    if (debugMode) {
        fprintf(stderr, "PID(left): %d\n", pid1);
        fprintf(stderr, "PID(right): %d\n", pid2);
    }

    if (left->blocking) {
        waitpid(pid1, NULL, 0);
        waitpid(pid2, NULL, 0);
        updateProcessStatus(process_list, pid1, TERMINATED);
        updateProcessStatus(process_list, pid2, TERMINATED);
    } 
}

void execute(cmdLine *pCmdLine, int debugMode) {
    if (strcmp(pCmdLine->arguments[0], "quit") == 0) {
        freeCmdLines(pCmdLine);
        freeProcessList(process_list);
        freeHistory();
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
    if (strcmp(pCmdLine->arguments[0], "procs") == 0) {
        printProcessList(&process_list);
        freeCmdLines(pCmdLine);
        return;
    }
    if (pCmdLine->next != NULL) {
        executePipe(pCmdLine, debugMode);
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
        } else {
            if (sig == SIGSTOP) {
                updateProcessStatus(process_list, pid, SUSPENDED);
            } else if (sig == SIGCONT) {
                updateProcessStatus(process_list, pid, RUNNING);
            }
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
            _exit(1);               
        }
    }

    else {
        if (debugMode) {
            fprintf(stderr, "PID: %d\n", pid);
            fprintf(stderr, "Executing command: %s\n", pCmdLine->arguments[0]);
        }
        addProcess(&process_list, pCmdLine, pid);
        if (pCmdLine->blocking) {   
            waitpid(pid, NULL, 0);
            updateProcessStatus(process_list, pid, TERMINATED);
        }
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
        char *toExecute = input;
        if (strcmp(input, "history\n") == 0) {
            printHistory();
            continue;
        }

        if (strcmp(input, "!!\n") == 0) {
            const char *last = getLastHistory();
            if (!last) {
                printf("No commands in history\n");
                continue;
            }
            toExecute = (char*)last;  
        }

        else if (input[0] == '!' && input[1] != '\0' && input[1] != '!') {
            int n = atoi(&input[1]);
            const char *cmd = getHistoryByIndex(n);
            if (!cmd) {
                printf("Invalid history index\n");
                continue;
            }
            toExecute = (char*)cmd;
        }
        addHistory(toExecute);

        char execLine[MAX_LINE];
        strncpy(execLine, toExecute, MAX_LINE-1);
        execLine[MAX_LINE-1] = '\0';
        cmdLine *pCmdLine = parseCmdLines(execLine);
        if (pCmdLine == NULL) {
            continue; 
        }
        execute(pCmdLine, debugMode);
    }
    freeProcessList(process_list);
    freeHistory();
    return 0;
}

