#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define MESSAGE_SIZE 1

int main(int argc, char *argv[]){
    int pid;
    char byte_buffer[MESSAGE_SIZE];

    int p_pc[2]; //pipe for parent to child
    int p_cp[2]; //pipe for child to parent

    //create pipes
    if(pipe(p_pc) < 0 || pipe(p_cp) < 0){
        fprintf(2, "Pipe creation failed\n");
        exit(1);
    }

    pid = fork();
    if(pid > 0){ //parent process
        close(p_pc[0]);
        close(p_cp[1]);

        byte_buffer[0] = 'p';
        write(p_pc[1], byte_buffer, MESSAGE_SIZE);
        close(p_pc[1]);

        if (read(p_cp[0], byte_buffer, MESSAGE_SIZE) != MESSAGE_SIZE){
            fprintf(2, "Read from child failed\n");
            exit(1);
        }

        printf("%d: received pong\n", getpid());
        wait(0);
        close(p_cp[0]);
        exit(0);
    }
    else { //child process
        close(p_pc[1]); 
        close(p_cp[0]);

        if (read(p_pc[0], byte_buffer, MESSAGE_SIZE) != MESSAGE_SIZE){
            fprintf(2, "Read from parent failed\n");
            exit(1);
        }
        printf("%d: received ping\n", getpid());
        write(p_cp[1], byte_buffer, MESSAGE_SIZE);

        close(p_pc[0]);
        close(p_cp[1]);
        exit(0);
    }
    exit(0);
}