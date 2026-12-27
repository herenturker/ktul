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
 * @brief Spawns a command as an asynchronous child process.
 *
 * @details Parses the command string into an argument array using
 *          split_command(), then creates a child process using fork().
 *          The child process executes the command using execvp().
 *          The parent process releases the allocated argument memory
 *          and returns the child's process ID without waiting for
 *          its execution to complete.
 *
 * @param cmd Command string to parse and execute.
 *
 * @return pid_t Process ID of the spawned child process on success,
 *               -1 if command parsing or process creation fails.
 *
 * @note If execvp() fails, the child process terminates with
 *       EXIT_FAILURE.
 * @note The caller is responsible for managing the child process
 *       lifecycle, including collecting its exit status using wait()
 *       or waitpid().
 */
static inline pid_t spawn_command_async(const char *cmd)
{
	char *cmd_copy = NULL;
	char **args = split_command(cmd, &cmd_copy);

	if (!args) {
		handle_error("Failed to parse command arguments.");
		return -1;
	}

	pid_t pid = fork();

	if (pid < 0) {
		free(args);
		free(cmd_copy);
		handle_error("fork() failed.");
		return -1;
	}

	if (pid == 0) {
		execvp(args[0], args);
		_exit(EXIT_FAILURE);
	}

	free(args);
	free(cmd_copy);
	return pid;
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
