#include "systemcalls.h"

/**
 * @param cmd the command to execute with system()
 * @return true if the command in @param cmd was executed
 *   successfully using the system() call, false if an error occurred,
 *   either in invocation of the system() call, or if a non-zero return
 *   value was returned by the command issued in @param cmd.
*/
bool do_system(const char *cmd)
{

/*
 * TODO  add your code here
 *  Call the system() function with the command set in the cmd
 *   and return a boolean true if the system() call completed with success
 *   or false() if it returned a failure
*/
    int status = system(cmd);
    
    if (-1 == status)
    {
	return false;
    }
    if (!WIFEXITED(status))
    {
	return false;
    }		
    if (0 != WEXITSTATUS(status))
    {
	return false;
    }
    return true;
}

/**
* @param count -The numbers of variables passed to the function. The variables are command to execute.
*   followed by arguments to pass to the command
*   Since exec() does not perform path expansion, the command to execute needs
*   to be an absolute path.
* @param ... - A list of 1 or more arguments after the @param count argument.
*   The first is always the full path to the command to execute with execv()
*   The remaining arguments are a list of arguments to pass to the command in execv()
* @return true if the command @param ... with arguments @param arguments were executed successfully
*   using the execv() call, false if an error occurred, either in invocation of the
*   fork, waitpid, or execv() command, or if a non-zero return value was returned
*   by the command issued in @param arguments with the specified arguments.
*/

bool do_exec(int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;


    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
        printf("command[%d] = %s\n", i, command[i]);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];
    va_end(args);
/*
 * TODO:
 *   Execute a system command by calling fork, execv(),
 *   and wait instead of system (see LSP page 161).
 *   Use the command[0] as the full path to the command to execute
 *   (first argument to execv), and use the remaining arguments
 *   as second argument to the execv() command.
 *
*/
    pid_t pid;
    int status;
    pid_t result;

    openlog("my_log", LOG_PID, LOG_USER);
    
    pid = fork();

    if (pid < 0)
    {
     syslog(LOG_ERR, "fork failed: %m");
     perror("fork failed.");
     closelog();
     return false;
    }

    if (pid == 0)
    {  
       execv(command[0], command);
       _exit(EXIT_FAILURE);
    }
    else {
	do {
    	   result = waitpid(pid, &status, 0);
	} while (result == -1 && errno == EINTR);

	if (result == -1) {
	   syslog(LOG_ERR, "Wait failed %m");
           closelog();
           return false;
        }
        
        if (WIFEXITED(status))
        {
           int exit_code = WEXITSTATUS(status);
           if (exit_code != 0)
           {
              syslog(LOG_WARNING, "Child %ld exited with non-zero status: %d", (long)pid, exit_code);
              closelog();
              return false;
           } else {
              syslog(LOG_INFO, "Child %ld compeleted with success.", (long)pid);
              closelog();
              return true;
	   }
        }
        else if  (WIFSIGNALED(status))
        {
          syslog(LOG_ERR, "Child %ld killed by signal %d.", (long)pid, WTERMSIG(status));
          closelog();
          return false;
	} 
   }
    
    closelog();
    return false;
}

/**
* @param outputfile - The full path to the file to write with command output.
*   This file will be closed at completion of the function call.
* All other parameters, see do_exec above
*/
bool do_exec_redirect(const char *outputfile, int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];
/*
 * TODO
 *   Call execv, but first using https://stackoverflow.com/a/13784315/1446624 as a refernce,
 *   redirect standard out to a file specified by outputfile.
 *   The rest of the behaviour is same as do_exec()
 *
*/
    va_end(args);

    pid_t pid;
    pid_t result;
    int status;
	
    openlog("my_log", LOG_PID, LOG_USER);
	
    pid = fork();

    if (pid < 0)
    {
     syslog(LOG_ERR, "fork failed: %m");
     closelog();
     return false;
    }
	
    if (pid == 0)
    {
	   int fd = open(outputfile,
                      O_WRONLY | O_CREAT | O_TRUNC,
                      0644);

        if (fd == -1)
        {
            syslog(LOG_ERR, "open failed: %m");
            _exit(EXIT_FAILURE);
        }

        if (dup2(fd, STDOUT_FILENO) == -1)
        {
            syslog(LOG_ERR, "dup2 failed: %m");
            close(fd);
            _exit(EXIT_FAILURE);
        }
	
	if (fd != STDOUT_FILENO)
	{
	    close(fd);
	}
	
       execv(command[0], command);
       perror("execv failed");
       syslog(LOG_ERR, "execv failed for path %s: %m", command[0]);
       closelog();
       return false;
       _exit(EXIT_FAILURE);
    }
    else {
        do {
           result = waitpid(pid, &status, 0);
        } while (result == -1 && errno == EINTR);

        if (result == -1) {
           syslog(LOG_ERR, "Wait failed %m");
           closelog();
           return false;
        }

        if (WIFEXITED(status))
        {
		   int exit_code = WEXITSTATUS(status);
           if (exit_code != 0)
           {
              syslog(LOG_WARNING, "Child %ld exited with non-zero status: %d", (long)pid, exit_code);
              closelog();
              return false;
           } else {
              syslog(LOG_INFO, "Child %ld compeleted with success.", (long)pid);
              closelog();
              return true;
           }
        }
        else if (WIFSIGNALED(status))
        {
          syslog(LOG_ERR, "Child %ld killed by signal %d.", (long)pid, WTERMSIG(status));
          closelog();
          return false;
        } 
   }
    closelog();
    return false;
}
