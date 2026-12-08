#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include "concat.h"

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		fprintf(stderr, "Usage: uir <directory>\n");
		return 1;
	}

	char *file_path = concat(argv[1], "bu");
	FILE *in_stream = fopen(file_path, "rb");
	free(file_path);
	if (!in_stream)
	{
		perror("uir BU");
		return 1;
	}

	while (1)
	{
		int src_port;
		int msg_len;

		if (fread(&src_port, sizeof src_port, 1, in_stream) != 1)
		{
			if (ferror(in_stream))
			{
				perror("uir: read port");
				return 1;
			}
			clearerr(in_stream);
			struct timespec pause_duration = {0, 10000000};
			nanosleep(&pause_duration, NULL);
			continue;
		}

		if (fread(&msg_len, sizeof msg_len, 1, in_stream) != 1)
		{
			perror("uir: read message length");
			return 1;
		}
		if (msg_len < 0 || msg_len > 65507)
		{
			fprintf(stderr, "uir: invalid message length %d\n", msg_len);
			return 1;
		}

		char *msg_buf = malloc((size_t)msg_len + 1);
		if (!msg_buf)
		{
			perror("malloc");
			return 1;
		}
		if (fread(msg_buf, 1, (size_t)msg_len, in_stream) != (size_t)msg_len)
		{
			perror("uir: read message");
			free(msg_buf);
			return 1;
		}

		msg_buf[msg_len] = '\0';
		printf("From port %d: %s\n", src_port, msg_buf);
		fflush(stdout);
		free(msg_buf);
	}
}
