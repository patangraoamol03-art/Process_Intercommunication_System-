#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *concat(const char *string, const char *filename)
{
	if (!string || !filename)
	{
		return NULL;
	}

	size_t string_length = strlen(string);
	size_t filename_length = strlen(filename);
	char *path = malloc(string_length + filename_length + 2);

	if (!path)
	{
		return NULL;
	}

	memcpy(path, string, string_length);
	path[string_length] = '/';
	memcpy(path + string_length + 1, filename, filename_length + 1);

	return path;
}
