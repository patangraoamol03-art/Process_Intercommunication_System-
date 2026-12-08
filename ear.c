#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "concat.h"

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		fprintf(stderr, "Usage: ear <listen-port> <directory>\n");
		return 1;
	}

	char *end_ptr;
	long listen_port = strtol(argv[1], &end_ptr, 10);
	
	if (!*argv[1] || *end_ptr || listen_port < 1 || listen_port > 65535)
	{
		fprintf(stderr, "ear: invalid port\n");
		return 1;
	}

	char *file_path = concat(argv[2], "eb");
	FILE *out_stream = fopen(file_path, "ab+");
	free(file_path);
	
	if (!out_stream)
	{
		perror("ear EB");
		return 1;
	}

	int sock_desc = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_desc < 0)
	{
		perror("socket");
		return 1;
	}

	struct sockaddr_in srv_addr;
	memset(&srv_addr, 0, sizeof srv_addr);
	srv_addr.sin_family = AF_INET;
	srv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	srv_addr.sin_port = htons((unsigned short)listen_port);
	if (bind(sock_desc, (struct sockaddr *)&srv_addr, sizeof srv_addr) < 0)
	{
		perror("ear bind");
		return 1;
	}

	while(1)
	{
		char buffer[65507];
		struct sockaddr_in remote_addr;
		socklen_t remote_addr_len = sizeof remote_addr;
		ssize_t bytes_received = recvfrom(sock_desc, buffer, sizeof buffer, 0,
		                                   (struct sockaddr *)&remote_addr,
		                                   &remote_addr_len);
		if (bytes_received < 0)
		{
			perror("ear recvfrom");
			continue;
		}

		int src_port = ntohs(remote_addr.sin_port);
		int msg_len = (int)bytes_received;
		size_t packet_size = sizeof src_port + sizeof msg_len + (size_t)msg_len;
		unsigned char *packet_buf = malloc(packet_size);
		if (!packet_buf)
		{
			perror("ear malloc");
			return 1;
		}

		memcpy(packet_buf, &src_port, sizeof src_port);
		memcpy(packet_buf + sizeof src_port, &msg_len, sizeof msg_len);
		memcpy(packet_buf + sizeof src_port + sizeof msg_len,
		       buffer, (size_t)msg_len);

		if (fwrite(packet_buf, 1, packet_size, out_stream) != packet_size || fflush(out_stream))
		{
			perror("ear write EB");
			free(packet_buf);
			return 1;
		}
		free(packet_buf);
	}
}
