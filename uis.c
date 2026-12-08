#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include "concat.h"

unsigned int strtoint(char *string)
{
	int index = 0;
	unsigned int number = 0;

	while (string[index] != '\0')
	{
		number = number * 10 + (string[index] - '0');
		index++;
	}

	return number;
}

unsigned int lenstr(char *string)
{
	int index = 0;

	while (string[index] != '\0')
	{
		index++;
	}

	return index;
}

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		printf("Usage: %s <system-directory> <listen-port>\n", argv[0]);
		return 1;
	}

	unsigned int listen_port = strtoint(argv[2]);
	if (listen_port < 1 || listen_port > 65535)
	{
		printf("Invalid listen port\n");
		return 1;
	}

	if (mkdir(argv[1], 0777) < 0 && access(argv[1], W_OK | X_OK) < 0)
	{
		printf("Could not create or access the system directory.\n");
		return 1;
	}

	const char *queue_names[] = {"ub", "bm", "eb"};
	for (size_t i = 0; i < sizeof queue_names / sizeof queue_names[0]; i++)
	{
		char *queue_path = concat(argv[1], queue_names[i]);
		FILE *q_file = fopen(queue_path, "wb");
		free(queue_path);
		if (!q_file)
		{
			printf("Could not reset communication files.\n");
			return 1;
		}
		fclose(q_file);
	}

	FILE *ub_stream;
	FILE *bu_stream;
	char *ub_file_path = concat(argv[1], "ub");
	char *bu_file_path = concat(argv[1], "bu");
	ub_stream = fopen(ub_file_path, "ab+");
	bu_stream = fopen(bu_file_path, "ab+");
	free(ub_file_path);
	free(bu_file_path);

	if (!ub_stream || !bu_stream)
	{
		printf("Could not open communication files.\n");
		return 1;
	}

	pid_t brain_pid = fork();
	if (brain_pid == 0)
	{
		execl("./brain", "brain", argv[2], argv[1], (char *)NULL);
		printf("Could not start brain.\n");
		return 1;
	}
	if (brain_pid < 0)
	{
		printf("Could not start brain.\n");
		return 1;
	}

	pid_t uir_pid = fork();
	if (uir_pid == 0)
	{
		execl("./uir", "uir", argv[1], (char *)NULL);
		printf("Could not start UIR.\n");
		return 1;
	}
	if (uir_pid < 0)
	{
		printf("Could not start UIR.\n");
		kill(brain_pid, SIGTERM);
		return 1;
	}

	char *msg_line = NULL;
	unsigned int target_dest;

	while (1)
	{
		printf("Destination port or (0 to quit): ");
		fflush(stdout);

		if (scanf("%d%*c", &target_dest) != 1)
		{
			break;
		}
		if (target_dest == 0)
		{
			break;
		}
		if (target_dest < 1 || target_dest > 65535)
		{
			printf("Enter a port from 1 to 65535.\n");
			continue;
		}

		printf("Message: ");
		fflush(stdout);
		if (scanf("%m[^\n]", &msg_line) != 1)
		{
			printf("Message must not be empty.\n");
			break;
		}

		int msg_len = (int)lenstr(msg_line);
		size_t packet_len = sizeof target_dest + sizeof msg_len + (size_t)msg_len;
		unsigned char *record_packet = malloc(packet_len);
		if (!record_packet)
		{
			perror("malloc");
			break;
		}

		size_t byte_offset = 0;
		memcpy(record_packet + byte_offset, &target_dest, sizeof target_dest);
		byte_offset += sizeof target_dest;
		memcpy(record_packet + byte_offset, &msg_len, sizeof msg_len);
		byte_offset += sizeof msg_len;
		memcpy(record_packet + byte_offset, msg_line, (size_t)msg_len);
		free(msg_line);
		msg_line = NULL;

		if (fwrite(record_packet, 1, packet_len, ub_stream) != packet_len || fflush(ub_stream))
		{
			printf("Could not write the message to UB.\n");
			free(record_packet);
			break;
		}

		free(record_packet);
	}

	free(msg_line);
	fclose(ub_stream);
	fclose(bu_stream);
	kill(brain_pid, SIGTERM);
	kill(uir_pid, SIGTERM);
	waitpid(brain_pid, NULL, 0);
	waitpid(uir_pid, NULL, 0);

	return 0;
}
