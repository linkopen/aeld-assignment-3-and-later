#include <fcntl.h>      // open(), O_WRONLY, O_CREAT, O_TRUNC
#include <unistd.h>     // write(), close()
#include <stdio.h>      // perror(), fprintf()
#include <stdlib.h>     // EXIT_SUCCESS, EXIT_FAILURE
#include <string.h>     // strlen()
#include <errno.h>
#include <syslog.h>

int main (int argc, char *argv[])
{
	if (argc != 3)
	{
		fprintf(stderr, "Usage %s <filename> <word>", argv[0]);
		syslog(LOG_ERR, "Invalid arguments, expected 2 arguments, bug get %d arguments\n", argc-1);
                closelog();
		return EXIT_FAILURE;
	}

	const char *filename = argv[1];
	const char *word = argv[2];
	
	int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd == -1)
	{
		syslog(LOG_ERR, "Failed to open '%s' : %s\n", filename, strerror(errno));
		closelog();
		return EXIT_FAILURE;
	}
	syslog(LOG_DEBUG, "Successfully open file %s \n", filename);

	size_t len = strlen(word);
	size_t total_written = 0;

	while (total_written < len)
	{
		ssize_t writelen = write(fd, word+total_written, len - total_written);
                if (-1 == writelen)
		{
			syslog(LOG_ERR, "Failed to write to '%s': %s \n", filename, strerror(errno));
			close(fd);
			closelog();
			return EXIT_FAILURE;
		}
		 
		total_written += writelen;
		syslog(LOG_DEBUG, "Wrote %ld chars to the file %s\n", total_written, filename);

      }

      if (write(fd,"\n", 1) == -1)
      {
	syslog(LOG_ERR, "Fail to write new line to the '%s': %s", filename, strerror(errno));
        close (fd);
	closelog();
	return EXIT_FAILURE;
      }

      syslog(LOG_DEBUG, "Finished writing word %s to file '%s'\n", word, filename);

      if (close(fd)==-1)
     {
	syslog(LOG_ERR, "Fail to close '%s': %s", filename, strerror(errno));
	closelog();
	return EXIT_FAILURE;
     }

     closelog();
     return EXIT_SUCCESS;
 }
