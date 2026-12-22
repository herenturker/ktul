/* SPDX-License-Identifier: MIT */
/*
 * File: src/include/utils.h
 * Description: Utility functions for ktul.
 */

#ifndef UTILS_H
#define UTILS_H

#include "../handle/handle.h"

#include <ctype.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <time.h>

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

#define CHECK_IO(expr)                                        \
	do {                                                  \
		if ((expr) < 0) {                             \
			handle_error(#expr " failed (exit)"); \
		}                                             \
	} while (0)

/* strftime returns size_t: 0 = failure (buffer too small) */
#define CHECK_STRFTIME(buf, size, fmt, tm)                                  \
	do {                                                                \
		if (strftime((buf), (size), (fmt), (tm)) == 0) {            \
			handle_error("strftime failed (buffer too small)"); \
		}                                                           \
	} while (0)

#define CHECK_SNPRINTF(buf, size, ...)                             \
	do {                                                       \
		int _n = snprintf((buf), (size), __VA_ARGS__);     \
		if (_n < 0) {                                      \
			handle_error("snprintf encoding error");   \
		} else if ((size_t)_n >= (size_t)(size)) {         \
			handle_error("snprintf truncated: " #buf); \
		}                                                  \
	} while (0)

/**
 * @brief Trim leading and trailing whitespace from a string.
 *
 * @param str The string to be trimmed. It will be modified in place.
 */
static inline void trim(char *str)
{
	if (str == NULL) {
		return;
	}

	char *end;

	while (isspace((unsigned char)*str)) {
		str++;
	}

	if (*str == 0) {
		return;
	}

	end = str + strlen(str) - 1;
	while (end > str && isspace((unsigned char)*end)) {
		end--;
	}

	end[1] = '\0';
}

/**
 * @brief Split a command string into an array of arguments.
 *
 * @param cmd The command string to be split.
 * @param cmd_copy_out Pointer to store the duplicated command string.
 * @return char** Array of argument strings. NULL on error.
 */
static inline char **split_command(const char *cmd, char **cmd_copy_out)
{
	if (!cmd || !cmd_copy_out) {
		return NULL;
	}

	char *copy = strdup(cmd);

	if (!copy) {
		return NULL;
	}

	size_t cap = 16;
	size_t count = 0;
	char **args = malloc(cap * sizeof(char *));

	if (!args) {
		free(copy);
		return NULL;
	}

	char *p = copy;

	while (*p) {
		while (*p == ' ' || *p == '\t' || *p == '\n') {
			p++;
		}

		if (*p == '\0') {
			break;
		}

		if (count + 1 >= cap) {
			cap *= 2;
			char **tmp = realloc(args, cap * sizeof(char *));

			if (!tmp) {
				free(args);
				free(copy);
				return NULL;
			}
			args = tmp;
		}

		char *dst = p;

		args[count++] = dst;
		char quote = 0;

		while (*p) {
			if (quote) {
				if (*p == quote) {
					quote = 0;
				} else {
					*dst++ = *p;
				}
			} else {
				if (*p == '"' || *p == '\'') {
					quote = *p;
				} else if (*p == ' ' || *p == '\t' ||
					   *p == '\n') {
					p++;
					break;
				} else {
					*dst++ = *p;
				}
			}
			p++;
		}

		if (quote != 0) {
			free(args);
			free(copy);
			return NULL;
		}

		*dst = '\0';
	}

	if (count == 0) {
		free(args);
		free(copy);
		return NULL;
	}

	args[count] = NULL;
	*cmd_copy_out = copy;
	return args;
}

/**
 * @brief Run a command in a child process and optionally capture its output.
 *
 * @param cmd The command to run.
 * @param output_out Pointer to store the output of the command (can be NULL).
 * @return int Exit status of the command. -1 on error.
 */
static inline int run_command_with_pid(const char *cmd, char **output_out)
{
	int pipefd[2];

	if (output_out != NULL) {
		*output_out = NULL;
		if (pipe(pipefd) == -1) {
			handle_error("Failed to create pipe.");
			return -1;
		}
	}

	char *cmd_copy = NULL;
	char **args = split_command(cmd, &cmd_copy);

	if (!args) {
		if (output_out != NULL) {
			close(pipefd[0]);
			close(pipefd[1]);
		}
		handle_error("Failed to parse command arguments.");
		return -1;
	}

	pid_t pid = fork();

	if (pid < 0) {
		free(args);
		free(cmd_copy);
		if (output_out != NULL) {
			close(pipefd[0]);
			close(pipefd[1]);
		}
		handle_error("fork() failed.");
		return -1;
	}

	if (pid == 0) {
		if (output_out != NULL) {
			close(pipefd[0]);
			if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
				_exit(EXIT_FAILURE);
			}
			close(pipefd[1]);
		}

		execvp(args[0], args);
		_exit(EXIT_FAILURE);
	}

	free(args);
	free(cmd_copy);

	if (output_out != NULL) {
		close(pipefd[1]);
		size_t cap = 1024;
		size_t len = 0;
		char *buf = malloc(cap);

		if (!buf) {
			close(pipefd[0]);
			waitpid(pid, NULL, 0);
			handle_error(
				"Failed to allocate buffer for process output.");
			return -1;
		}

		ssize_t n;

		while ((n = read(pipefd[0], buf + len, cap - len - 1)) > 0) {
			len += (size_t)n;
			if (len + 1 >= cap) {
				cap *= 2;
				char *tmp = realloc(buf, cap);

				if (!tmp) {
					free(buf);
					close(pipefd[0]);
					waitpid(pid, NULL, 0);
					handle_error(
						"Failed to reallocate buffer for process output.");
					return -1;
				}
				buf = tmp;
			}
		}
		buf[len] = '\0';
		close(pipefd[0]);
		*output_out = buf;
	}

	int status = 0;

	if (waitpid(pid, &status, 0) == -1) {
		handle_error("waitpid() failed.");
		return -1;
	}

	if (WIFEXITED(status)) {
		return WEXITSTATUS(status);
	}

	return -1;
}

/**
 * @brief Append unique lines from the source string to the destination string.
 *
 * @param dest Pointer to the destination string (will be reallocated if needed).
 * @param dest_len Pointer to the current length of the destination string.
 * @param dest_cap Pointer to the current capacity of the destination string.
 * @param src The source string containing lines to append.
 */
static inline void append_unique_lines(char **dest, size_t *dest_len,
				       size_t *dest_cap, const char *src)
{
	if (dest == NULL || dest_len == NULL || dest_cap == NULL ||
	    src == NULL) {
		return;
	}

	const char *line_start = src;

	while (*line_start != '\0') {
		const char *line_end = strchr(line_start, '\n');
		size_t line_len = line_end ? (size_t)(line_end - line_start) :
					     strlen(line_start);

		if (line_len > 0) {
			char *line = strndup(line_start, line_len);

			if (line != NULL) {
				int exists = 0;

				if (*dest != NULL) {
					const char *p = *dest;

					while (*p != '\0') {
						const char *nl =
							strchr(p, '\n');
						size_t len =
							nl ? (size_t)(nl - p) :
							     strlen(p);
						if (len == line_len &&
						    strncmp(p, line,
							    line_len) == 0) {
							exists = 1;
							break;
						}
						if (!nl) {
							break;
						}
						p = nl + 1;
					}
				}

				if (!exists) {
					size_t needed =
						*dest_len + line_len + 2;
					if (needed > *dest_cap) {
						size_t new_cap =
							(*dest_cap == 0) ?
								1024 :
								*dest_cap * 2;
						while (new_cap < needed) {
							new_cap *= 2;
						}
						char *tmp =
							realloc(*dest, new_cap);
						if (tmp != NULL) {
							*dest = tmp;
							*dest_cap = new_cap;
						}
					}
					if (*dest != NULL &&
					    *dest_len + line_len + 2 <=
						    *dest_cap) {
						(void)memcpy(*dest + *dest_len,
							     line, line_len);
						*dest_len += line_len;
						(*dest)[(*dest_len)++] = '\n';
						(*dest)[*dest_len] = '\0';
					}
				}
				free(line);
			}
		}

		if (!line_end) {
			break;
		}
		line_start = line_end + 1;
	}
}

/**
 * @brief Join an array of patch file paths into a single space-separated string.
 *
 * @param files Array of patch file paths.
 * @param count Number of patch files in the array.
 * @return char* The joined string of patch file paths. NULL on error.
 */
static inline char *join_patch_files(char **files, int count)
{
	if (files == NULL || count < 0) {
		return NULL;
	}

	for (int i = 0; i < count; i++) {
		if (files[i] == NULL) {
			return NULL;
		}
	}

	size_t total_len = 1;

	for (int i = 0; i < count; i++) {
		total_len += strlen(files[i]) + (i < count - 1 ? 1 : 0);
	}

	char *joined = malloc(total_len);

	if (!joined) {
		return NULL;
	}

	char *cursor = joined;

	for (int i = 0; i < count; i++) {
		size_t file_len = strlen(files[i]);

		(void)memcpy(cursor, files[i], file_len);
		cursor += file_len;
		if (i < count - 1) {
			*cursor++ = ' ';
		}
	}
	*cursor = '\0';
	return joined;
}

#endif // UTILS_H