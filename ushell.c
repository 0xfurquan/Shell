#include<stdio.h>
#include<unistd.h>
#include<string.h>
#include<sys/wait.h>
#include<stdlib.h>
#include<fcntl.h>
#include<sys/types.h>
#include<sys/stat.h>

#define MAX_LINE 80


void tokenize_cmd(char cmd[],char *args[]){
    int i=0;
    memset(args, 0, (MAX_LINE/2 + 1) * sizeof(char *));
    if (!fgets(cmd, MAX_LINE, stdin)) {
      args[0] = NULL;
      return;
    }
    cmd[strcspn(cmd,"\n")]='\0';
    char *str=strtok(cmd," ");
    args[i++]=str;
    while(str){
      str=strtok(NULL," ");
      args[i++]=str;
    }
}

void duplicate(char *one[], char *two[]){
  int i=0;
  while(two[i]){
    one[i]=strdup(two[i]);
    i++;
  }
  one[i]=NULL;
}

int checkRD(char *args[]){
  int i=0;
  while(args[i]){
    if( !strcmp(args[i],">") || !strcmp(args[i],"<") ) 
      return i;
    i++;
  }
  return -1;
}

int pipeCheck(char *args[]){
  int i=0;
  while(args[i]){
    if(!strcmp(args[i],"|")){
      return i;
    }
    i++;
  }
  return -1;
}

int main(){
  char *args[MAX_LINE/2 + 1];
  int run_status=1;
  char *prev[MAX_LINE/2 + 1] = {NULL};
  char cmd[MAX_LINE];
  while(run_status){
    printf("myshell> ");
    fflush(stdout);
    // Getting Input
    tokenize_cmd(cmd,args);
    if(args[0] == NULL) continue;
    
    if(args[0] && !strcmp(args[0],"exit")){
      run_status=0;
      continue;
    }
    // history Check!!
    if(strcmp(args[0],"!!") == 0){
      if(!prev[0]){
        printf("No Command history\n");
        continue;
      }
      duplicate(args,prev);    
    }
    // Fork a child for the command or pipeline
    pid_t pid = fork();
    
    if(pid < 0){
      printf("FORK FAILED!\n");
      continue;
    }else if(!pid){
      int p = pipeCheck(args);
      if(p >= 0){
        int fd[2];
        char *firstCmd[MAX_LINE/2 + 1] = {NULL};
        char *secondCmd[MAX_LINE/2 + 1] = {NULL};
        int i;

        for(i = 0; i < p; i++)
          firstCmd[i] = args[i];
        firstCmd[p] = NULL;

        for(i = p + 1; args[i]; i++)
          secondCmd[i - p - 1] = args[i];
        secondCmd[i - p - 1] = NULL;

        if(pipe(fd) < 0){
          fprintf(stderr,"PC: Cannot Allocate a Pipe\n");
          exit(1);
        }

        pid_t leftPid = fork();
        if(leftPid < 0){
          fprintf(stderr,"LeftPid: FORK FAILED\n");
          exit(1);
        }else if(!leftPid){
          close(fd[0]);
          dup2(fd[1], STDOUT_FILENO);
          close(fd[1]);
          execvp(firstCmd[0], firstCmd);
          fprintf(stderr,"LC: exec didn't work\n");
          exit(1);
        }

        pid_t rightPid = fork();
        if(rightPid < 0){
          fprintf(stderr,"RightPid: FORK FAILED\n");
          exit(1);
        }else if(!rightPid){
          close(fd[1]);
          dup2(fd[0], STDIN_FILENO);
          close(fd[0]);
          execvp(secondCmd[0], secondCmd);
          fprintf(stderr,"RC: exec didn't work\n");
          exit(1);
        }

        close(fd[0]);
        close(fd[1]);
        waitpid(leftPid, NULL, 0);
        waitpid(rightPid, NULL, 0);
        exit(0);
      }

      // I/O redirection 
      int c = checkRD(args);
      // Output Redirecter stdout==1
      // Input Redirecter stdin == 0
      if(c >= 0){
        if (args[c+1] == NULL) {
          fprintf(stderr, "FileName Required\n");
          exit(1);
        }
        int fd;
        if(!strcmp(args[c],">")){
          fd = open(args[c+1],O_WRONLY | O_CREAT | O_TRUNC, 0666);
          dup2(fd,STDOUT_FILENO);
        }
        if(!strcmp(args[c],"<")){
          fd = open(args[c+1],O_RDONLY);
          dup2(fd,STDIN_FILENO);
        }
        close(fd);
        args[c]=NULL;
        args[c+1]=NULL;
      }

      // MAIN EXECUTION 
      execvp(args[0],args);
      fprintf(stderr,"exec didn't worked\n");
      exit(1);

    }else{
      /*Whatever the Parent does*/
      waitpid(pid, NULL, 0);
      if(strcmp(args[0],"!!")){
        int i=0;
        while(prev[i]) free(prev[i++]);
        duplicate(prev,args);
      }
    }
    
  }
  return 0;

}
  
  

