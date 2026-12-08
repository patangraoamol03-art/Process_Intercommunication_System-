#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/wait.h>
#include "concat.h"

static FILE *init_file_stream(const char *dir_path, const char *file_name, const char *access_mode)
{
	char *full_path = concat(dir_path, file_name);
	FILE *fp = fopen(full_path, access_mode);
	free(full_path);

	return fp;
}

static int relay_record(FILE *src_file, FILE *dest_file)
{
	int target_port;
	int msg_len;

	if (fread(&target_port, sizeof target_port, 1, src_file) != 1)
	{
		if (ferror(src_file))
		{
			return -1;
		}
		clearerr(src_file);
		return 0;
	}

	if (fread(&msg_len, sizeof msg_len, 1, src_file) != 1)
	{
		return -1;
	}
	if (msg_len < 0 || msg_len > 65507)
	{
		fprintf(stderr, "brain: invalid record length %d\n", msg_len);
		return -1;
	}

	size_t block_size = sizeof target_port + sizeof msg_len + (size_t)msg_len;
	unsigned char *data_block = malloc(block_size);
	if (!data_block)
	{
		return -1;
	}

	memcpy(data_block, &target_port, sizeof target_port);
	memcpy(data_block + sizeof target_port, &msg_len, sizeof msg_len);

	if (fread(data_block + sizeof target_port + sizeof msg_len, 1,
	          (size_t)msg_len, src_file) != (size_t)msg_len)
	{
		free(data_block);
		return -1;
	}

	if (fwrite(data_block, 1, block_size, dest_file) != block_size ||
	    fflush(dest_file) != 0)
	{
		free(data_block);
		return -1;
	}

	free(data_block);
	return 1;
}

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		fprintf(stderr, "Usage: brain <listen-port> <system-directory>\n");
		return 1;
	}

	const char *sys_dir = argv[2];

	FILE *ub = init_file_stream(sys_dir, "ub", "rb");
	FILE *eb = init_file_stream(sys_dir, "eb", "ab+");
	FILE *bm = init_file_stream(sys_dir, "bm", "ab+");
	FILE *bu = init_file_stream(sys_dir, "bu", "ab+");

	if (!ub || !eb || !bm || !bu)
	{
		perror("brain open files");
		return 1;
	}

	pid_t mouth_pid = fork();
	
	if (mouth_pid == 0)
	{
		execl("./mouth", "mouth", sys_dir, (char *)NULL);
		perror("exec mouth");
		return 1;
	}
	if (mouth_pid < 0)
	{
		perror("fork mouth");
		return 1;
	}

	pid_t ear_pid = fork();
	if (ear_pid == 0)
	{
		execl("./ear", "ear", argv[1], sys_dir, (char *)NULL);
		perror("exec ear");
		return 1;
	}

	if (ear_pid < 0)
	{
		perror("fork ear");
		kill(mouth_pid, SIGTERM);
		return 1;
	}

	while (1)
	{
		int out_status = relay_record(ub, bm);
		int in_status = relay_record(eb, bu);

		if (out_status < 0 || in_status < 0)
		{
			fprintf(stderr, "brain: communication file error\n");
			break;
		}

		if (!out_status && !in_status)
		{
			struct timespec pause_time = {0, 10000000};
			nanosleep(&pause_time, NULL);
		}
	}

	kill(mouth_pid, SIGTERM);
	kill(ear_pid, SIGTERM);
	waitpid(mouth_pid, NULL, 0);
	waitpid(ear_pid, NULL, 0);

	return 0;
}

