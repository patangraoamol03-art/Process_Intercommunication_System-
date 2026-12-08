#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "concat.h"

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		fprintf(stderr, "Usage: mouth <directory>\n");
		return 1;
	}

	char *file_path = concat(argv[1], "bm");
	FILE *in_stream = fopen(file_path, "rb");
	free(file_path);
	if (!in_stream)
	{
		perror("mouth BM");
		return 1;
	}

	int sock_desc = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_desc < 0)
	{
		perror("socket");
		return 1;
	}

	while(1)
	{
		int target_port;
		int msg_len;

		if (fread(&target_port, sizeof target_port, 1, in_stream) != 1)
		{
			if (ferror(in_stream))
			{
				perror("mouth read BM");
				break;
			}
			clearerr(in_stream);
			struct timespec pause_duration = {0, 10000000};
			nanosleep(&pause_duration, NULL);
			continue;
		}

		if (fread(&msg_len, sizeof msg_len, 1, in_stream) != 1)
		{
			perror("mouth read BM length");
			break;
		}
		if (msg_len < 0 || msg_len > 65507)
		{
			fprintf(stderr, "mouth: invalid BM record\n");
			return 1;
		}

		char *msg_buffer = malloc(msg_len ? (size_t)msg_len : 1);
		if (!msg_buffer)
		{
			perror("malloc");
			return 1;
		}
		if (fread(msg_buffer, 1, (size_t)msg_len, in_stream) != (size_t)msg_len)
		{
			free(msg_buffer);
			perror("mouth read BM message");
			return 1;
		}
		if (target_port < 1 || target_port > 65535)
		{
			free(msg_buffer);
			fprintf(stderr, "mouth: invalid destination port\n");
			return 1;
		}

		struct sockaddr_in dest_addr;
		memset(&dest_addr, 0, sizeof dest_addr);
		dest_addr.sin_family = AF_INET;
		dest_addr.sin_port = htons((unsigned short)target_port);
		dest_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

		if (sendto(sock_desc, msg_buffer, (size_t)msg_len, 0,
		           (struct sockaddr *)&dest_addr, sizeof dest_addr) < 0)
		{
			perror("mouth sendto");
		}
		free(msg_buffer);
	}

	close(sock_desc);
	fclose(in_stream);
	return 0;
}
