#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <string.h>


#define BUFSIZE 128
#define FILE_NAME_SIZE 100
#define CHILD_PROGRAM_NAME "child"

void exit_with_msg(char *msg) {
    write(STDERR_FILENO,msg,strlen(msg));
    exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {

    int parent_to_child[2];
    if (pipe(parent_to_child) != 0) {
        exit_with_msg("error: failed to create pipe\n");
    }
    
    int child_to_parent[2];
    if (pipe(child_to_parent) != 0) {
        exit_with_msg("error: failed to create pipe\n");
    }

    const pid_t child = fork();

    switch (child)
    {
    case -1:
        exit_with_msg("error: failed to spawn new process\n");

    case 0:// child
        close(parent_to_child[1]);
        close(child_to_parent[0]);

        dup2(parent_to_child[0],STDIN_FILENO);
        close(parent_to_child[0]);
        dup2(child_to_parent[1],STDOUT_FILENO);
        close(child_to_parent[1]);

        char *args[] = {CHILD_PROGRAM_NAME,NULL};
        int status = execv("./child",args);

        if (status == -1) {
            exit_with_msg("error: failed to exec into new exectuable image\n");
        }

    default: // parent
        close(parent_to_child[0]);
        close(child_to_parent[1]);
        
        char buf[BUFSIZE];
        int b_read = 0, b_write = 0;
        char file_name[FILE_NAME_SIZE];

        b_read = read(STDIN_FILENO, file_name, FILE_NAME_SIZE);
        if(b_read < 0) {exit_with_msg("error: failed to read from the STDIN_FILENO\n");}

        b_write = write(parent_to_child[1],file_name, b_read);
        if(b_write < 0) {exit_with_msg("error: failed to write to the pipe\n");}

        char msg[] = {"warning: name of file will be cut"};
        if(b_write < b_read) {write(parent_to_child[1],msg,sizeof(msg));}

        int code;
        while((b_read = read(STDIN_FILENO,buf,BUFSIZE)) > 0){
            if (buf[0] == '\n') {break;}
            if ((b_write = write(parent_to_child[1],buf,b_read)) < 0 || b_write < b_read) {
                exit_with_msg("error: failed to write to the pipe\n");
            }
            if (read(child_to_parent[0],&code,sizeof(code)) == 0) {exit(1);}

        }
        if (b_read < 0){
            exit_with_msg("error: failed to read from the pipe\n");
        }
        close(parent_to_child[1]);
        wait(NULL);

        break;
    }
}