#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void)
{
    int fd[2];                              
    char *cmd1[] = {"ls", "-l", NULL};    
    char *cmd2[] = {"grep", ".c", NULL};    

    if (pipe(fd) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    pid_t pid1 = fork();
    if (pid1 == -1) {
        perror("fork #1");
        return EXIT_FAILURE;
    }
    if (pid1 == 0) {
        close(fd[0]);                      
        if (dup2(fd[1], STDOUT_FILENO) == -1) {
            perror("dup2 #1");
            _exit(EXIT_FAILURE);
        }
        close(fd[1]);                       
        execvp(cmd1[0], cmd1);
        perror("execvp #1");               
        _exit(EXIT_FAILURE);
    }

    pid_t pid2 = fork();
    if (pid2 == -1) {
        perror("fork #2");
        return EXIT_FAILURE;
    }
    if (pid2 == 0) {
        close(fd[1]);                      
        if (dup2(fd[0], STDIN_FILENO) == -1) {
            perror("dup2 #2");
            _exit(EXIT_FAILURE);
        }
        close(fd[0]);
        execvp(cmd2[0], cmd2);
        perror("execvp #2");
        _exit(EXIT_FAILURE);
    }

    close(fd[0]);                           
    close(fd[1]);                           

    int st1, st2;
    waitpid(pid1, &st1, 0);
    waitpid(pid2, &st2, 0);

    printf("[Батьківський процес]: Конвеєр (PID %d | PID %d) успішно виконано.\n",
           (int)pid1, (int)pid2);
    return EXIT_SUCCESS;
}
