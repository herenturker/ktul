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

/**
 * @brief Trim leading and trailing whitespace from a string.
 *
 * @param str The string to be trimmed. It will be modified in place.
 */
static inline void trim(char *str)
{
	char *end;

	while (isspace((unsigned char)*str))
		str++;
	if (*str == 0)
		return;

	end = str + strlen(str) - 1;
	while (end > str && isspace((unsigned char)*end))
		end--;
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
 * @brief Build a command string to execute a script with the given arguments.
 *
 * @param config_path Path to the configuration file.
 * @param filepath Path to the file to be processed by the script.
 * @param key Key in the configuration file to find the script path.
 * @param extra_args Additional arguments to pass to the script (can be NULL).
 * @return char* The constructed command string. NULL on error.
 */
static char *build_script_command(const char *config_path, const char *filepath,
				  const char *key, const char *extra_args)
{
	if (filepath == NULL || config_path == NULL) {
		handle_error("Invalid argument provided.");
		return NULL;
	}

	FILE *file = fopen(filepath, "r");

	if (file == NULL) {
		handle_error("Failed to open patch file for reading.");
		return NULL;
	}
	fclose(file);

	FILE *script_file = fopen(config_path, "r");

	if (script_file == NULL) {
		handle_error("Cannot open .ktulconfig file.");
		return NULL;
	}

	char line[LINE_BUF_SIZE];
	char *script_file_path = NULL;
	size_t key_len = strlen(key);

	while (fgets(line, sizeof(line), script_file)) {
		trim(line);
		if (strncmp(line, key, key_len) == 0) {
			free(script_file_path);
			script_file_path = strdup(line + key_len);
			break;
		}
	}

	fclose(script_file);

	if (script_file_path == NULL) {
		handle_error("Script path not found in .ktulconfig.");
		return NULL;
	}

	size_t script_len = strlen(script_file_path);
	size_t filepath_len = strlen(filepath);
	size_t extra_args_len =
		(extra_args && extra_args[0] != '\0') ? strlen(extra_args) : 0;
	size_t command_len = script_len + filepath_len + extra_args_len +
			     (extra_args_len > 0 ? 3 : 2);
	char *command = malloc(command_len);

	if (command == NULL) {
		free(script_file_path);
		handle_error("Failed to allocate memory for command.");
		return NULL;
	}

	char *cursor = command;

	memcpy(cursor, script_file_path, script_len);
	cursor += script_len;
	*cursor++ = ' ';
	if (extra_args_len > 0) {
		memcpy(cursor, extra_args, extra_args_len);
		cursor += extra_args_len;
		*cursor++ = ' ';
	}
	memcpy(cursor, filepath, filepath_len);
	cursor += filepath_len;
	*cursor = '\0';

	free(script_file_path);
	trim(command);
	return command;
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
	if (src == NULL) {
		return;
	}

	const char *line_start = src;

	while (*line_start != '\0') {
		const char *line_end = strchr(line_start, '\n');
		size_t line_len = line_end ? (size_t)(line_end - line_start) :
					     strlen(line_start);

		if (line_len > 0) {
			char *line = strndup(line_start, line_len);

			if (line) {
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
						if (!nl)
							break;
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
						while (new_cap < needed)
							new_cap *= 2;
						char *tmp =
							realloc(*dest, new_cap);
						if (tmp) {
							*dest = tmp;
							*dest_cap = new_cap;
						}
					}
					if (*dest != NULL &&
					    *dest_len + line_len + 2 <=
						    *dest_cap) {
						memcpy(*dest + *dest_len, line,
						       line_len);
						*dest_len += line_len;
						(*dest)[(*dest_len)++] = '\n';
						(*dest)[*dest_len] = '\0';
					}
				}
				free(line);
			}
		}

		if (!line_end)
			break;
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

		memcpy(cursor, files[i], file_len);
		cursor += file_len;
		if (i < count - 1) {
			*cursor++ = ' ';
		}
	}
	*cursor = '\0';
	return joined;
}

/**
 * @brief Extract the clean subject line from a raw subject string.
 *
 * @param raw_subject The raw subject string (e.g., from a patch file).
 * @return char* The cleaned subject line. NULL on error.
 */
static char *extract_clean_subject(const char *raw_subject)
{
	const char *p = raw_subject;
	const char *bracket_end = strchr(p, ']');

	if (bracket_end != NULL && *(bracket_end + 1) != '\0')
		p = bracket_end + 1;

	while (*p == ' ' || *p == '\t')
		p++;

	return strdup(p);
}

/**
 * @brief Run the "quilt push" command in a child process.
 *
 * @return int 0 on success, -1 on error.
 */
static int run_quilt_push(void)
{
	pid_t pid = fork();

	if (pid < 0)
		return -1;

	if (pid == 0) {
		char *args[] = { "quilt", "push", NULL };

		setenv("QUILT_PATCHES", "debian/patches", 1);
		execvp("quilt", args);
		_exit(EXIT_FAILURE);
	}

	int wstatus;

	if (waitpid(pid, &wstatus, 0) == -1)
		return -1;

	return (WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 0) ? 0 : -1;
}

/**
 * @brief Run the "quilt pop" command in a child process.
 *
 * @return int 0 on success, -1 on error.
 */
static int run_dch_append(const char *entry_msg)
{
	pid_t pid = fork();

	if (pid < 0)
		return -1;

	if (pid == 0) {
		char *args[] = { "dch", "-a", (char *)(uintptr_t)entry_msg,
				 NULL };

		execvp("dch", args);
		_exit(EXIT_FAILURE);
	}

	int wstatus;

	if (waitpid(pid, &wstatus, 0) == -1)
		return -1;

	return (WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 0) ? 0 : -1;
}

/**
 * @brief Decode a MIME-encoded UTF-8 string (e.g., from email headers).
 *
 * @param src The source string to decode.
 * @param dst The destination buffer to store the decoded string.
 * @param dst_size The size of the destination buffer.
 */
static void decode_mime_utf8(const char *src, char *dst, size_t dst_size)
{
	const char *p = src;
	size_t out = 0;

	/* Check if string starts with =?UTF-8?q? or =?utf-8?Q? */
	if (strncasecmp(p, "=?UTF-8?Q?", 10) == 0) {
		p += 10;
		while (*p != '\0' && out + 1 < dst_size) {
			if (p[0] == '?' && p[1] == '=') {
				p += 2;
				continue;
			}
			if (*p == '_') {
				dst[out++] = ' ';
				p++;
			} else if (*p == '=' && isxdigit((unsigned char)p[1]) &&
				   isxdigit((unsigned char)p[2])) {
				char hex[3] = { p[1], p[2], '\0' };

				dst[out++] = (char)strtol(hex, NULL, 16);
				p += 3;
			} else {
				dst[out++] = *p++;
			}
		}
		dst[out] = '\0';
		return;
	}

	snprintf(dst, dst_size, "%s", src);
}

/**
 * @brief Fallback function to update the changelog when dch is not available.
 *
 * @param summary The summary of the change to add to the changelog.
 * @param bug_no The bug number associated with the change (can be NULL).
 * @return int 0 on success, -1 on error.
 */
static int fallback_update_changelog(const char *summary, const char *bug_no)
{
	FILE *in = fopen("debian/changelog", "r");
	FILE *out = fopen("debian/changelog.tmp", "w");
	char first_line[LINE_BUF_SIZE];
	char line[LINE_BUF_SIZE];
	char date_buf[64];
	time_t now = time(NULL);
	struct tm *tm_info = localtime(&now);

	if (in == NULL || out == NULL || tm_info == NULL) {
		if (in)
			fclose(in);
		if (out)
			fclose(out);
		return -1;
	}

	/* RFC-2822 date format required by Debian Policy */
	strftime(date_buf, sizeof(date_buf), "%a, %d %b %Y %H:%M:%S %z",
		 tm_info);

	if (fgets(first_line, sizeof(first_line), in) == NULL) {
		fclose(in);
		fclose(out);
		return -1;
	}

	if (strstr(first_line, "UNRELEASED") != NULL) {
		/* Append bullet under existing UNRELEASED block */
		fputs(first_line, out);
		while (fgets(line, sizeof(line), in) != NULL) {
			if (strncmp(line, " -- ", 4) == 0) {
				if (bug_no != NULL && bug_no[0] != '\0')
					fprintf(out, "  * %s (Closes: #%s)\n\n",
						summary, bug_no);
				else
					fprintf(out, "  * %s\n\n", summary);
				fputs(line, out);
				break;
			}
			fputs(line, out);
		}
		while (fgets(line, sizeof(line), in) != NULL)
			fputs(line, out);
	} else {
		/* Parse "linux (6.12.121-1) trixie; urgency=medium" and bump -1 -> -2 */
		char pkg[64] = "linux";
		char ver[64] = "0.0.0";
		int rev = 1;

		if (sscanf(first_line, "%63s (%63[^-)-]-%d)", pkg, ver, &rev) ==
		    3)
			rev++;

		fprintf(out, "%s (%s-%d) UNRELEASED; urgency=medium\n\n", pkg,
			ver, rev);
		if (bug_no != NULL && bug_no[0] != '\0')
			fprintf(out, "  * %s (Closes: #%s)\n\n", summary,
				bug_no);
		else
			fprintf(out, "  * %s\n\n", summary);

		const char *name = getenv("DEBFULLNAME");
		const char *email = getenv("DEBEMAIL");

		fprintf(out, " -- %s <%s>  %s\n\n", name ? name : "AUTHOR_NAME",
			email ? email : "AUTHOR_EMAIL", date_buf);

		fputs(first_line, out);
		while (fgets(line, sizeof(line), in) != NULL)
			fputs(line, out);
	}

	fclose(in);
	fclose(out);
	return rename("debian/changelog.tmp", "debian/changelog");
}

#endif // UTILS_H