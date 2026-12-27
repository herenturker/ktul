// SPDX-License-Identifier: MIT
/*
 * File: src/command/command.c
 * Description: Command handling functions for ktul.
 */

#include "command.h"
#include "../handle/handle.h"
#include "../config/config.h"
#include "../include/utils.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <limits.h>
#include <sys/stat.h>

const char *command_git = "git send-email \\\n";

/**
 * @brief Default virtual testing configuration.
 */
static const char *default_virtual_configuration =
	"qemu-system-x86_64\n"
	"-machine q35,accel=kvm\n"
	"-cpu host\n"
	"-smp 4\n"
	"-m 4G\n"
	"-kernel arch/x86/boot/bzImage\n"
	"-initrd initramfs.cpio.gz\n"
	"-append \"console=ttyS0 nokaslr panic=-1 oops=panic\"\n"
	"-nographic\n"
	"-no-reboot\n"
	"-snapshot\n"
	"-device virtio-rng-pci";

/**
 * @brief Virtual testing configuration flags.
 */
static const char *virtual_testing_flags =
	"-machine q35,accel=kvm\n"
	"-cpu host\n"
	"-initrd initramfs.cpio.gz\n"
	"-append \"console=ttyS0 nokaslr panic=-1 oops=panic\"\n"
	"-nographic\n"
	"-no-reboot\n"
	"-snapshot\n"
	"-device virtio-rng-pci";

/**
 * @brief Structure to hold command flag information.
 */
struct cmd_flag {
	uint32_t bit;
	const char *str;
};

/**
 * @brief Array of command flags for git send-email.
 */
static const struct cmd_flag send_flags[] = {
	{ FLAG_ANNOTATE, "--annotate \\\n" },
	{ FLAG_DRY_RUN, "--dry-run \\\n" },
	{ FLAG_CONFIRM, "--confirm=always \\\n" }
};

#define NUM_SEND_FLAGS (ARRAY_SIZE(send_flags))

/**
 * @brief Checks whether a filesystem path exists.
 *
 * @details Uses stat() to retrieve information about the specified path.
 *          Returns whether the operation succeeds, regardless of whether
 *          the path refers to a regular file, directory, or another
 *          filesystem object.
 *
 * @param path Path to the filesystem object to check.
 *
 * @return int 1 if the path exists, 0 otherwise.
 */
static int path_exists(const char *path)
{
	struct stat st;
	return (stat(path, &st) == 0);
}

/**
 * @brief Checks whether a file can be opened using the specified mode.
 *
 * @details Attempts to open the file with fopen(). If the operation
 *          succeeds, the file is immediately closed using CHECK_IO().
 *
 * @param path Path to the file to open.
 * @param mode File access mode passed to fopen() (e.g., "r", "w", "a").
 *
 * @return int 1 if the file is successfully opened and closed, 0 if fopen()
 *             fails.
 *
 * @note The function does not perform any read or write operations.
 */
static int can_open_file(const char *path, const char *mode)
{
	FILE *f = fopen(path, mode);
	if (f == NULL) {
		return 0;
	}
	CHECK_IO(fclose(f));
	return 1;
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
	if ((summary == NULL) || (summary[0] == '\0')) {
		handle_error(
			"fallback_update_changelog: summary is NULL or empty");
		return -1;
	}

	FILE *in = fopen("debian/changelog", "r");
	FILE *out = fopen("debian/changelog.tmp", "w");
	char first_line[LINE_BUF_SIZE];
	char line[LINE_BUF_SIZE];
	char date_buf[64];
	time_t now = time(NULL);
	const struct tm *tm_info = localtime(&now);

	if (in == NULL || out == NULL || tm_info == NULL) {
		if (in) {
			CHECK_IO(fclose(in));
		}
		if (out) {
			CHECK_IO(fclose(out));
		}
		return -1;
	}

	/* RFC-2822 date format required by Debian Policy */
	CHECK_STRFTIME(date_buf, sizeof(date_buf), "%a, %d %b %Y %H:%M:%S %z",
		       tm_info);

	if (fgets(first_line, sizeof(first_line), in) == NULL) {
		CHECK_IO(fclose(in));
		CHECK_IO(fclose(out));
		return -1;
	}

	if (strstr(first_line, "UNRELEASED") != NULL) {
		/* Append bullet under existing UNRELEASED block */
		int inserted = 0;
		while (fgets(line, sizeof(line), in) != NULL) {
			if (!inserted && strncmp(line, " -- ", 4) == 0) {
				if (bug_no != NULL && bug_no[0] != '\0') {
					CHECK_IO(fprintf(
						out, "  * %s (Closes: #%s)\n\n",
						summary, bug_no));
				} else {
					CHECK_IO(fprintf(out, "  * %s\n\n",
							 summary));
				}
				inserted = 1;
			}
			CHECK_IO(fputs(line, out));
		}

	} else {
		/* Parse "linux (6.12.121-1) trixie; urgency=medium" and bump -1 -> -2 */
		char pkg[64] = "linux";
		char ver[64] = "0.0.0";
		int rev = 1;

		// NOLINTNEXTLINE(cert-err34-c) -- sscanf return IS checked (==3)
		if (sscanf(first_line, "%63s (%63[^-)-]-%d)", pkg, ver, &rev) ==
		    3) {
			rev++;
		}

		CHECK_IO(fprintf(out,
				 "%s (%s-%d) UNRELEASED; urgency=medium\n\n",
				 pkg, ver, rev));
		if (bug_no != NULL && bug_no[0] != '\0') {
			CHECK_IO(fprintf(out, "  * %s (Closes: #%s)\n\n",
					 summary, bug_no));
		} else {
			CHECK_IO(fprintf(out, "  * %s\n\n", summary));
		}

		const char *name = getenv("DEBFULLNAME");
		const char *email = getenv("DEBEMAIL");

		CHECK_IO(fprintf(out, " -- %s <%s>  %s\n\n",
				 name ? name : "AUTHOR_NAME",
				 email ? email : "AUTHOR_EMAIL", date_buf));

		CHECK_IO(fputs(first_line, out));
		while (fgets(line, sizeof(line), in) != NULL) {
			CHECK_IO(fputs(line, out));
		}
	}

	CHECK_IO(fclose(in));
	CHECK_IO(fclose(out));
	return rename("debian/changelog.tmp", "debian/changelog");
}

/**
 * @brief Run the "quilt push" command in a child process.
 *
 * @return int 0 on success, -1 on error.
 */
static int run_quilt_push(void)
{
	pid_t pid = fork();

	if (pid < 0) {
		return -1;
	}

	if (pid == 0) {
		if (ktul_apply_sandbox(SANDBOX_PROFILE_DEBIAN_RW, NULL, NULL) !=
		    0) {
			_exit(EXIT_FAILURE);
		}
		char cmd[] = "quilt";
		char sub[] = "push";
		char *args[] = { cmd, sub, NULL };

		if (setenv("QUILT_PATCHES", "debian/patches", 1) != 0) {
			_exit(EXIT_FAILURE);
		}

		execvp("quilt", args);
		_exit(EXIT_FAILURE);
	}

	int wstatus;

	if (waitpid(pid, &wstatus, 0) == -1) {
		return -1;
	}

	return (WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 0) ? 0 : -1;
}

/**
 * @brief Run the "quilt pop" command in a child process.
 *
 * @return int 0 on success, -1 on error.
 */
static int run_dch_append(const char *entry_msg)
{
	if ((entry_msg == NULL) || (entry_msg[0] == '\0')) {
		handle_error("run_dch_append: entry_msg is NULL or empty");
		return -1;
	}

	pid_t pid = fork();

	if (pid < 0) {
		return -1;
	}

	if (pid == 0) {
		if (ktul_apply_sandbox(SANDBOX_PROFILE_DEBIAN_RW, NULL, NULL) !=
		    0) {
			_exit(EXIT_FAILURE);
		}
		char cmd[] = "dch";
		char flag[] = "-a";
		char *args[] = { cmd, flag, (char *)(uintptr_t)entry_msg,
				 NULL };

		execvp("dch", args);
		_exit(EXIT_FAILURE);
	}

	int wstatus;

	if (waitpid(pid, &wstatus, 0) == -1) {
		return -1;
	}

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
	if ((src == NULL) || (dst == NULL) || (dst_size == 0)) {
		return;
	}

	const char *p = src;

	/* Check if string starts with =?UTF-8?q? or =?utf-8?Q? */
	if (strncasecmp(p, "=?UTF-8?Q?", 10) == 0) {
		size_t out = 0;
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
				const char hex[3] = { p[1], p[2], '\0' };

				dst[out++] = (char)strtol(hex, NULL, 16);
				p += 3;
			} else {
				dst[out++] = *p++;
			}
		}
		dst[out] = '\0';
		return;
	}

	CHECK_SNPRINTF(dst, dst_size, "%s", src);
}

/**
 * @brief Extract the clean subject line from a raw subject string.
 *
 * @param raw_subject The raw subject string (e.g., from a patch file).
 * @return char* The cleaned subject line. NULL on error.
 */
static char *extract_clean_subject(const char *raw_subject)
{
	if (raw_subject == NULL) {
		return NULL;
	}

	const char *p = raw_subject;
	const char *bracket_end = strchr(p, ']');

	if (bracket_end != NULL && *(bracket_end + 1) != '\0') {
		p = bracket_end + 1;
	}

	while (*p == ' ' || *p == '\t') {
		p++;
	}

	return strdup(p);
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
	if ((filepath == NULL) || (filepath[0] == '\0') ||
	    (config_path == NULL) || (config_path[0] == '\0') ||
	    (key == NULL) || (key[0] == '\0')) {
		handle_error("build_script_command: invalid arguments");
		return NULL;
	}

	FILE *file = fopen(filepath, "r");

	if (file == NULL) {
		handle_error("Failed to open patch file for reading.");
		return NULL;
	}
	CHECK_IO(fclose(file));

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

	CHECK_IO(fclose(script_file));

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
	char *command = (char *)malloc(command_len);

	if (command == NULL) {
		free(script_file_path);
		handle_error("Failed to allocate memory for command.");
		return NULL;
	}

	char *cursor = command;

	(void)memcpy(cursor, script_file_path, script_len);
	cursor += script_len;
	*cursor++ = ' ';
	if (extra_args_len > 0) {
		(void)memcpy(cursor, extra_args, extra_args_len);
		cursor += extra_args_len;
		*cursor++ = ' ';
	}
	(void)memcpy(cursor, filepath, filepath_len);
	cursor += filepath_len;
	*cursor = '\0';

	free(script_file_path);
	trim(command);
	return command;
}

/**
 * @brief Build a command string to execute a script with the given arguments.
 *
 * @param config_path Path to the configuration file.
 * @param filepath Path to the file to be processed by the script.
 * @param key Key to look for in the configuration file.
 * @param extra_args Additional arguments to pass to the script.
 * @return char* Command string to execute. NULL on error.
 */
char *create_email_send_command(const char *email_list, const char *file,
				uint32_t flags)
{
	if ((!email_list) || (!email_list[0]) || (!file) || (!file[0])) {
		handle_error(
			"create_email_send_command: email_list or file is empty");
		return NULL;
	}

	if ((flags == 0) || (flags & ~FLAG_ALL)) {
		handle_error(
			"create_email_send_command: invalid or empty flags");
		return NULL;
	}

	size_t total_len =
		strlen(command_git) + strlen(email_list) + strlen(file) + 1;

	for (size_t i = 0; i < NUM_SEND_FLAGS; i++) {
		if (flags & send_flags[i].bit) {
			total_len += strlen(send_flags[i].str);
		}
	}

	char *full_command = (char *)malloc(total_len);

	if (!full_command) {
		handle_error("Failed to allocate memory for full command.");
		return NULL;
	}

	char *cursor = full_command;
	size_t part_len = strlen(command_git);

	(void)memcpy(cursor, command_git, part_len);
	cursor += part_len;
	for (size_t i = 0; i < NUM_SEND_FLAGS; i++) {
		if (flags & send_flags[i].bit) {
			part_len = strlen(send_flags[i].str);
			(void)memcpy(cursor, send_flags[i].str, part_len);
			cursor += part_len;
		}
	}

	part_len = strlen(email_list);
	(void)memcpy(cursor, email_list, part_len);
	cursor += part_len;
	part_len = strlen(file);
	(void)memcpy(cursor, file, part_len);
	cursor += part_len;
	*cursor = '\0';

	return full_command;
}

/**
 * @brief Constructs the recipients command using the maintainer script path
 *        specified in the configuration file and the provided patch files.
 *
 * @details Validates the configuration file path and patch file paths,
 *          verifies that all patch files can be opened for reading, and
 *          retrieves the MAINTAINER_PATH entry from the configuration file.
 *          Combines the maintainer script path with the patch file paths
 *          to construct the final command string.
 *
 * @param config_path Path to the .ktulconfig configuration file.
 * @param patches Array of patch file paths to be passed to the command.
 * @param count Number of patch file paths in the patches array.
 * @param flags Command flags (currently unused).
 *
 * @return char* Dynamically allocated command string on success.
 * @return NULL If the arguments are invalid, a patch file cannot be opened,
 *              the configuration file cannot be read, MAINTAINER_PATH is
 *              missing, or memory allocation fails.
 *
 * @note The caller is responsible for freeing the returned command string.
 * @note The flags parameter is currently ignored.
 */
char *get_recipients_command(const char *config_path, char **patches, int count,
			     uint32_t flags)
{
	(void)flags;

	if ((config_path == NULL) || (config_path[0] == '\0') ||
	    (patches == NULL) || (count <= 0)) {
		handle_error("get_recipients_command: invalid arguments");
		return NULL;
	}

	if ((flags == 0) || (flags & ~FLAG_ALL)) {
		handle_error("get_recipients_command: invalid or empty flags");
		return NULL;
	}

	for (int i = 0; i < count; i++) {
		if (patches[i] == NULL || patches[i][0] == '\0') {
			handle_error("Invalid patch file path.");
			return NULL;
		}
		FILE *f = fopen(patches[i], "r");
		if (f == NULL) {
			handle_error("Failed to open patch file for reading.");
			return NULL;
		}
		CHECK_IO(fclose(f));
	}

	FILE *script_file = fopen(config_path, "r");
	if (script_file == NULL) {
		handle_error("Cannot open .ktulconfig file.");
		return NULL;
	}

	static const char key[] = "MAINTAINER_PATH=";
	size_t key_len = sizeof(key) - 1;
	char line[LINE_BUF_SIZE];
	char *script_path = NULL;

	while (fgets(line, sizeof(line), script_file)) {
		trim(line);
		if (strncmp(line, key, key_len) == 0) {
			free(script_path);
			script_path = strdup(line + key_len);
			break;
		}
	}
	CHECK_IO(fclose(script_file));

	if (script_path == NULL) {
		handle_error("MAINTAINER_PATH not found in .ktulconfig.");
		return NULL;
	}

	char *joined = join_patch_files(patches, count);
	if (joined == NULL) {
		free(script_path);
		return NULL;
	}

	size_t script_len = strlen(script_path);
	size_t joined_len = strlen(joined);
	size_t cmd_len = script_len + 1 + joined_len + 1;
	char *cmd = (char *)malloc(cmd_len);

	if (cmd == NULL) {
		free(script_path);
		free(joined);
		handle_error("Failed to allocate memory for command.");
		return NULL;
	}

	(void)memcpy(cmd, script_path, script_len);
	cmd[script_len] = ' ';
	(void)memcpy(cmd + script_len + 1, joined, joined_len);
	cmd[cmd_len - 1] = '\0';

	free(script_path);
	free(joined);
	trim(cmd);
	return cmd;
}

/**
 * @brief Build a command string to execute the checkpatch script with the given arguments.
 *
 * @param config_path Path to the configuration file.
 * @param filepath Path to the file to be processed by the script.
 * @param flags Command flags to determine if checkpatch should be run.
 * @return char* The constructed command string for checkpatch. NULL if not applicable or on error.
 */
char *check_patch_command(const char *config_path, const char *filepath,
			  uint32_t flags)
{
	if (!(flags & FLAG_CHECKPATCH)) {
		return NULL;
	}

	return build_script_command(config_path, filepath, "CHECKPATCH_PATH=",
				    "--strict --codespell --subjective");
}

/**
 * @brief Run the virtual testing command based on user input and configuration.
 *
 * @param config_path Path to the configuration file.
 * @param flags Command flags to determine if virtual testing should be run.
 * @return int 0 on success, -1 on error.
 */
int run_virtual_testing_command(const char *config_path, uint32_t flags)
{
	if (!(flags & FLAG_VIRTUAL_TESTING)) {
		return 0;
	}

	if (config_path == NULL) {
		handle_error(
			"Invalid config path provided for virtual testing.");
		return -1;
	}

	int status = -1;
	char *virtual_config_status = NULL;
	char *proceed = NULL;
	char *script_file_path = NULL;
	char *custom_virtual_configuration = NULL;
	char *filepath = NULL;
	char *memory_size = NULL;
	char *cpu_count = NULL;
	char *ans = NULL;

	virtual_config_status = handle_question(
		"Do you want to run virtual testing with DEFAULT CONFIG? (y/n): ");
	if (virtual_config_status == NULL) {
		handle_error("Failed to get user input for virtual testing.");
		goto cleanup;
	}

	if (strcmp(virtual_config_status, "y\n") == 0 ||
	    strcmp(virtual_config_status, "Y\n") == 0) {
		handle_info("Virtual testing with DEFAULT CONFIG.");
		handle_info("Default virtual testing configuration:");
		(void)fprintf(stdout, "%s\n", default_virtual_configuration);

		proceed = handle_question(
			"Do you want to proceed with this configuration? (Press Enter to continue or Ctrl+C to cancel): ");
		if (proceed == NULL) {
			handle_error(
				"Failed to get user input for proceeding with default virtual configuration.");
			goto cleanup;
		}

		if (run_command_with_pid(default_virtual_configuration, NULL,
					 SANDBOX_PROFILE_NONE, NULL) != 0) {
			handle_error("Virtual testing command failed.");
			goto cleanup;
		}

		handle_success("Virtual testing completed successfully!");
		status = 0;
		goto cleanup;
	} else if (strcmp(virtual_config_status, "n\n") == 0 ||
		   strcmp(virtual_config_status, "N\n") == 0) {
		handle_info("Virtual testing with CUSTOM CONFIG.");
	} else {
		handle_error(
			"Invalid input for virtual testing configuration choice.");
		goto cleanup;
	}

	FILE *script_file = fopen(config_path, "r");

	if (script_file == NULL) {
		handle_error("Cannot open .ktulconfig file.");
		goto cleanup;
	}

	char line[LINE_BUF_SIZE];

	while (fgets(line, sizeof(line), script_file)) {
		trim(line);
		if (strncmp(line, "DEFAULT_VIRTUAL_TESTER=", 23) == 0) {
			free(script_file_path);
			script_file_path = strdup(line + 23);
			if (script_file_path) {
				trim(script_file_path);
			}
			break;
		}
	}
	CHECK_IO(fclose(script_file));

	if (script_file_path == NULL) {
		handle_error(
			"DEFAULT_VIRTUAL_TESTER not found in .ktulconfig.");
		goto cleanup;
	}

	filepath = handle_question(
		"Running virtual testing for the kernel image: ");
	if (filepath == NULL) {
		handle_error("Invalid kernel image path provided.");
		goto cleanup;
	}
	trim(filepath);
	if (strlen(filepath) == 0) {
		handle_error("Invalid kernel image path provided.");
		goto cleanup;
	}

	memory_size = handle_question(
		"Enter memory size for the virtual machine (e.g., 512M, 1G): ");
	if (memory_size == NULL) {
		handle_error("Invalid memory size provided.");
		goto cleanup;
	}
	trim(memory_size);
	size_t mem_len = strlen(memory_size);

	if (mem_len < 2 || (memory_size[mem_len - 1] != 'M' &&
			    memory_size[mem_len - 1] != 'G')) {
		handle_error(
			"Memory size must end with 'M' or 'G' (e.g., 512M, 1G).");
		goto cleanup;
	}

	cpu_count = handle_question(
		"Enter number of CPUs for the virtual machine: ");
	if (cpu_count == NULL) {
		handle_error("Invalid CPU count provided.");
		goto cleanup;
	}
	trim(cpu_count);
	char *end = NULL;
	errno = 0;
	long cpu_n = strtol(cpu_count, &end, 10);
	if (errno != 0 || end == cpu_count || *end != '\0' || cpu_n <= 0 ||
	    cpu_n > INT_MAX) {
		handle_error("CPU count must be a positive integer.");
		goto cleanup;
	}

	size_t cmd_len = strlen(script_file_path) + strlen(filepath) +
			 strlen(memory_size) + strlen(cpu_count) +
			 strlen(virtual_testing_flags) + 64;

	custom_virtual_configuration = (char *)malloc(cmd_len);
	if (custom_virtual_configuration == NULL) {
		handle_error(
			"Failed to allocate memory for custom virtual configuration.");
		goto cleanup;
	}

	char *cursor = custom_virtual_configuration;
	const char *parts[] = {
		script_file_path, " -kernel ", filepath,
		" -m ",		  memory_size, " -smp ",
		cpu_count,	  " ",	       virtual_testing_flags
	};
	for (size_t i = 0; i < ARRAY_SIZE(parts); ++i) {
		size_t part_len = strlen(parts[i]);

		(void)memcpy(cursor, parts[i], part_len);
		cursor += part_len;
	}
	*cursor = '\0';

	handle_info("Custom virtual testing configuration:");
	CHECK_IO(fprintf(stdout, "%s\n", custom_virtual_configuration));

	ans = handle_question(
		"Do you want to proceed with this custom configuration? (Press Enter to continue or Ctrl+C to cancel): ");
	if (ans == NULL) {
		handle_error(
			"Failed to get user input for proceeding with custom virtual configuration.");
		goto cleanup;
	}

	int ret = run_command_with_pid(custom_virtual_configuration, NULL,
				       SANDBOX_PROFILE_NONE, NULL);

	if (ret != 0) {
		handle_error("Virtual testing command failed.");
		status = ret;
		goto cleanup;
	}

	handle_success("Virtual testing completed successfully!");
	status = 0;

cleanup:
	free(virtual_config_status);
	free(proceed);
	free(script_file_path);
	free(custom_virtual_configuration);
	free(filepath);
	free(memory_size);
	free(cpu_count);
	free(ans);
	return status;
}

/**
 * @brief Run Debian package management commands based on user input and configuration.
 *
 * @param config_path Path to the configuration file.
 * @param opts Pointer to ktul_opts structure containing command-line options.
 * @param patch_files Array of patch file paths to process.
 * @param patch_count Number of patch files in the array.
 * @return int 0 on success, -1 on error.
 */
int run_deb_pkg_management_command(const char *config_path,
				   const ktul_opts *opts, char **patch_files,
				   int patch_count)
{
	(void)config_path;

	if (opts == NULL) {
		handle_error(
			"Invalid arguments provided to run_deb_pkg_management_command.");
		return -1;
	}
	if (patch_count < 0) {
		handle_error(
			"run_deb_pkg_management_command: negative patch_count");
		return -1;
	}
	if (patch_count > 0 && patch_files == NULL) {
		handle_error("run_deb_pkg_management_command: patch_files NULL "
			     "with non-zero patch_count");
		return -1;
	}

	if (opts->flags & FLAG_CVE_CHECK) {
		int ret = check_debian_cve(opts->cve_id);
		if (ret != 0) {
			handle_error("Failed to run cve-check command.");
			return ret;
		}
	}

	for (int i = 0; i < patch_count; i++) {
		const char *target_patch = patch_files[i];

		if (opts->flags & FLAG_DEP3) {
			int ret = apply_dep3_header(target_patch,
						    opts->dep3_origin,
						    opts->debian_bug);
			if (ret != 0) {
				handle_error("Failed to run dep3 command.");
				return ret;
			}
		}

		if (opts->flags & FLAG_QUILT_IMPORT) {
			int ret = import_patch_to_quilt(target_patch);
			if (ret != 0) {
				handle_error(
					"Failed to run quilt-import command.");
				return ret;
			}
		}

		if (opts->flags & FLAG_CHANGELOG) {
			int ret = update_debian_changelog(target_patch,
							  opts->debian_bug);
			if (ret != 0) {
				handle_error(
					"Failed to run changelog command.");
				return ret;
			}
		}
	}

	return 0;
}

/**
 * @brief Apply DEP-3 header to a patch file.
 *
 * @param patch_path Path to the patch file.
 * @param origin_arg Origin URL for the DEP-3 header.
 * @param bug_no Debian bug number for the DEP-3 header.
 * @return int 0 on success, -1 on error.
 */
int apply_dep3_header(const char *patch_path, const char *origin_arg,
		      const char *bug_no)
{
	int status = -1;
	FILE *in_file = NULL;
	FILE *out_file = NULL;
	char *patch_hash = NULL;
	char *origin_url = NULL;
	char *description = NULL;
	char *author = NULL;
	char *tmp_path = NULL;
	char line[LINE_BUF_SIZE];
	char date_buf[32];
	time_t now;
	const struct tm *tm_info;

	const char *from_hash_key = "From ";
	const char *from_author_key = "From: ";
	const char *subject_key = "Subject: ";
	const char *bug_debian_key = "Bug-Debian: ";
	const char *origin_key = "Origin: ";
	const char *description_key = "Description: ";
	const char *date_key = "Last-Update: ";
	const char *forwarded_key = "Forwarded: ";
	const char *author_key = "Author: ";

	if ((patch_path == NULL) || (patch_path[0] == '\0')) {
		handle_error(
			"Invalid patch path provided to apply_dep3_header.");
		goto cleanup;
	}

	in_file = fopen(patch_path, "r");
	if (in_file == NULL) {
		handle_error("Failed to open patch file for reading.");
		goto cleanup;
	}

	/* Extract commit hash, Author, and Subject from patch headers */
	while (fgets(line, sizeof(line), in_file) != NULL) {
		/* Empty line marks the end of email/patch headers */
		if (line[0] == '\n' || line[0] == '\r') {
			break;
		}

		if (strncmp(line, "Origin:", 7) == 0) {
			handle_info("DEP-3 header already present; skipping.");
			status = 0;
			goto cleanup;
		}

		trim(line);

		if (patch_hash == NULL &&
		    strncmp(line, from_hash_key, strlen(from_hash_key)) == 0) {
			char *hash_start = line + strlen(from_hash_key);
			char *space = strchr(hash_start, ' ');

			if (space != NULL) {
				*space = '\0';
			}

			patch_hash = strdup(hash_start);
		} else if (author == NULL &&
			   strncmp(line, from_author_key,
				   strlen(from_author_key)) == 0) {
			char decoded_author[LINE_BUF_SIZE];

			decode_mime_utf8(line + strlen(from_author_key),
					 decoded_author,
					 sizeof(decoded_author));
			author = strdup(decoded_author);

		} else if (description == NULL &&
			   strncmp(line, subject_key, strlen(subject_key)) ==
				   0) {
			description = extract_clean_subject(
				line + strlen(subject_key));
		}
	}

	if (patch_hash == NULL &&
	    (origin_arg == NULL || origin_arg[0] == '\0')) {
		handle_error(
			"Failed to extract patch hash and no origin URL provided.");
		goto cleanup;
	}

	/* Origin URL düzeltmesi */
	if (origin_arg != NULL && origin_arg[0] != '\0') {
		size_t arg_len = strlen(origin_arg);

		if (origin_arg[arg_len - 1] == '/' && patch_hash != NULL) {
			size_t url_len = arg_len + strlen(patch_hash) + 1;

			origin_url = (char *)malloc(url_len);
			if (origin_url == NULL) {
				goto cleanup;
			}
			CHECK_SNPRINTF(origin_url, url_len, "%s%s", origin_arg,
				       patch_hash);
		} else {
			origin_url = strdup(origin_arg);
		}
	} else {
		const char *k_host = "git.kernel.org";
		size_t url_len = strlen("https://") + strlen(k_host) +
				 strlen("/linus/") + strlen(patch_hash) + 1;

		origin_url = (char *)malloc(url_len);
		if (origin_url == NULL) {
			goto cleanup;
		}
		CHECK_SNPRINTF(origin_url, url_len, "https://%s/linus/%s",
			       k_host, patch_hash);
	}

	if (origin_url == NULL) {
		handle_error("Failed to construct origin URL.");
		goto cleanup;
	}

	/* Format current date (YYYY-MM-DD) for Last-Update */
	now = time(NULL);
	tm_info = localtime(&now);
	if (tm_info == NULL ||
	    strftime(date_buf, sizeof(date_buf), "%Y-%m-%d", tm_info) == 0) {
		handle_error("Failed to format current date for DEP-3 header.");
		goto cleanup;
	}

	/* Open temporary file for atomic replacement */
	size_t tmp_len = strlen(patch_path) + strlen(".tmp") + 1;

	tmp_path = (char *)malloc(tmp_len);
	if (tmp_path == NULL) {
		handle_error(
			"Failed to allocate memory for temporary file path.");
		goto cleanup;
	}
	CHECK_SNPRINTF(tmp_path, tmp_len, "%s.tmp", patch_path);

	out_file = fopen(tmp_path, "w");
	if (out_file == NULL) {
		handle_error("Failed to open temporary file for writing.");
		goto cleanup;
	}

	/* Write DEP-3 metadata block at the top */
	if (description != NULL) {
		CHECK_IO(fprintf(out_file, "%s%s\n", description_key,
				 description));
	}
	if (author != NULL) {
		CHECK_IO(fprintf(out_file, "%s%s\n", author_key, author));
	}

	CHECK_IO(fprintf(out_file, "%supstream, %s\n", origin_key, origin_url));

	if (bug_no != NULL && bug_no[0] != '\0') {
		if (strncmp(bug_no, "http", 4) == 0) {
			CHECK_IO(fprintf(out_file, "%s%s\n", bug_debian_key,
					 bug_no));
		} else {
			const char *b_host = "bugs.debian.org";

			CHECK_IO(fprintf(out_file, "%shttps://%s/%s\n",
					 bug_debian_key, b_host, bug_no));
		}
	}

	CHECK_IO(fprintf(out_file, "%snot-needed\n", forwarded_key));
	CHECK_IO(fprintf(out_file, "%s%s\n\n", date_key, date_buf));

	/* Copy original patch content below DEP-3 header */
	if (fseek(in_file, 0L, SEEK_SET) != 0) {
		handle_error("fseek failed");
		goto cleanup;
	}
	while (fgets(line, sizeof(line), in_file) != NULL) {
		if (fputs(line, out_file) == EOF) {
			handle_error("Failed while writing patch content.");
			goto cleanup;
		}
	}

	CHECK_IO(fclose(in_file));
	in_file = NULL;

	if (fclose(out_file) != 0) {
		out_file = NULL;
		handle_error("Failed to flush temporary patch file.");
		goto cleanup;
	}
	out_file = NULL;

	/* Atomically replace original patch file */
	if (rename(tmp_path, patch_path) != 0) {
		handle_error(
			"Failed to replace original patch with DEP-3 version.");
		goto cleanup;
	}

	handle_info("Successfully applied DEP-3 header to patch.");
	status = 0;

cleanup:
	if (in_file != NULL) {
		CHECK_IO(fclose(in_file));
	}
	if (out_file != NULL) {
		CHECK_IO(fclose(out_file));
	}
	if (status != 0 && tmp_path != NULL) {
		CHECK_IO(remove(tmp_path));
	}

	free(patch_hash);
	free(origin_url);
	free(description);
	free(author);
	free(tmp_path);
	return status;
}

/**
 * @brief Import a patch into the quilt system.
 *
 * @param patch_path Path to the patch file to be imported.
 * @return int 0 on success, -1 on error.
 */
int import_patch_to_quilt(const char *patch_path)
{
	int status = -1;
	FILE *src_file = NULL;
	FILE *dst_file = NULL;
	FILE *series_file = NULL;
	char *dest_path = NULL;
	const char *patch_name = NULL;
	const char *slash = NULL;
	size_t bytes_read;

	char *buf = (char *)malloc(4096);
	if (buf == NULL) {
		handle_error("Failed to allocate copy buffer.");
		goto cleanup;
	}

	if (patch_path == NULL || patch_path[0] == '\0') {
		handle_error(
			"Invalid patch path provided to import_patch_to_quilt.");
		goto cleanup;
	}

	if (!can_open_file("debian/patches/series", "r+")) {
		handle_error(
			"Cannot open debian/patches/series (run from Debian package root).");
		goto cleanup;
	}

	/* Extract filename safely (handle both "foo.patch" and "/path/to/foo.patch") */
	slash = strrchr(patch_path, '/');
	patch_name = (slash != NULL) ? (slash + 1) : patch_path;

	if (patch_name[0] == '\0') {
		handle_error("Invalid patch filename.");
		goto cleanup;
	}

	/* Create target directories if they don't exist */
	if (mkdir("debian/patches/bugfix", 0755) != 0 && errno != EEXIST) {
		handle_error(
			"Failed to create debian/patches/bugfix directory.");
		goto cleanup;
	}
	if (mkdir("debian/patches/bugfix/all", 0755) != 0 && errno != EEXIST) {
		handle_error(
			"Failed to create debian/patches/bugfix/all directory.");
		goto cleanup;
	}

	/* Build destination path: debian/patches/bugfix/all/<patch_name> */
	size_t dest_len =
		strlen("debian/patches/bugfix/all/") + strlen(patch_name) + 1;

	dest_path = (char *)malloc(dest_len);
	if (dest_path == NULL) {
		handle_error("Failed to allocate memory for destination path.");
		goto cleanup;
	}
	CHECK_SNPRINTF(dest_path, dest_len, "debian/patches/bugfix/all/%s",
		       patch_name);

	/* Copy patch file chunk by chunk */
	src_file = fopen(patch_path, "rb");
	if (src_file == NULL) {
		handle_error("Failed to open source patch file.");
		goto cleanup;
	}

	dst_file = fopen(dest_path, "wb");
	if (dst_file == NULL) {
		handle_error("Failed to create destination patch file.");
		goto cleanup;
	}

	while ((bytes_read = fread(buf, 1, sizeof(buf), src_file)) > 0) {
		if (fwrite(buf, 1, bytes_read, dst_file) != bytes_read) {
			handle_error(
				"Failed while writing destination patch file.");
			goto cleanup;
		}
		if (bytes_read < sizeof(buf)) {
			break;
		}
	}

	if (ferror(src_file)) {
		handle_error("Error occurred while reading source patch file.");
		goto cleanup;
	}

	CHECK_IO(fclose(src_file));
	src_file = NULL;
	CHECK_IO(fclose(dst_file));
	dst_file = NULL;

	/* Append relative patch path to debian/patches/series */
	series_file = fopen("debian/patches/series", "a");
	if (series_file == NULL) {
		handle_error(
			"Failed to open debian/patches/series for appending.");
		goto cleanup;
	}

	if (fprintf(series_file, "bugfix/all/%s\n", patch_name) < 0) {
		handle_error("Failed to write entry to debian/patches/series.");
		goto cleanup;
	}

	CHECK_IO(fclose(series_file));
	series_file = NULL;

	/* Check if this is a full kernel tree or a packaging-only (debian/) repo */
	if (path_exists("Makefile") && path_exists("drivers")) {
		handle_info(
			"Full kernel tree detected; testing with 'quilt push'...");
		if (run_quilt_push() != 0) {
			handle_error(
				"quilt push failed! There may be a patch conflict.");
			status = -1;
			goto cleanup;
		} else {
			handle_info(
				"Patch successfully imported and applied via quilt.");
			status = 0;
		}
	} else {
		handle_info(
			"Packaging-only repository detected (no kernel source); "
			"skipping 'quilt push' to keep tree clean.");
		status = 0;
	}

cleanup:
	if (src_file != NULL) {
		CHECK_IO(fclose(src_file));
	}
	if (dst_file != NULL) {
		CHECK_IO(fclose(dst_file));
	}
	if (series_file != NULL) {
		CHECK_IO(fclose(series_file));
	}
	free(dest_path);
	free(buf);
	return status;
}

/**
 * @brief Update the debian/changelog file with a new entry based on the patch summary.
 *
 * @param patch_path Path to the patch file to extract the summary from.
 * @param bug_no Debian bug number to include in the changelog entry (optional).
 * @return int 0 on success, -1 on error.
 */
int update_debian_changelog(const char *patch_path, const char *bug_no)
{
	int status = -1;
	FILE *patch_file = NULL;
	char *summary = NULL;
	char *changelog_msg = NULL;
	char line[LINE_BUF_SIZE];
	const char *subject_key = "Subject: ";

	if ((patch_path == NULL) || (patch_path[0] == '\0')) {
		handle_error(
			"Invalid patch path provided to update_debian_changelog.");
		return -1;
	}

	if (!can_open_file("debian/changelog", "r+")) {
		handle_error(
			"Cannot open debian/changelog (run from Debian package root).");
		return -1;
	}

	patch_file = fopen(patch_path, "r");
	if (patch_file == NULL) {
		handle_error(
			"Failed to open patch file for changelog summary.");
		goto cleanup;
	}

	while (fgets(line, sizeof(line), patch_file) != NULL) {
		/* Stop when reaching the patch diff section */
		if (strncmp(line, "---", 3) == 0) {
			break;
		}

		trim(line);
		if (strncmp(line, subject_key, strlen(subject_key)) == 0) {
			summary = extract_clean_subject(line +
							strlen(subject_key));
			break;
		}
		if (summary == NULL &&
		    strncmp(line, "Description: ", strlen("Description: ")) ==
			    0) {
			summary = strdup(line + strlen("Description: "));
			break;
		}
	}

	CHECK_IO(fclose(patch_file));
	patch_file = NULL;

	if (summary == NULL || summary[0] == '\0') {
		handle_error("Failed to extract Subject line from patch file.");
		goto cleanup;
	}

	if (bug_no != NULL && bug_no[0] != '\0') {
		size_t msg_len = strlen(summary) + strlen(bug_no) + 32;

		changelog_msg = (char *)malloc(msg_len);
		if (changelog_msg == NULL) {
			handle_error(
				"Failed to allocate memory for changelog entry.");
			goto cleanup;
		}
		CHECK_SNPRINTF(changelog_msg, msg_len, "%s (Closes: #%s)",
			       summary, bug_no);
	} else {
		changelog_msg = strdup(summary);
		if (changelog_msg == NULL) {
			handle_error("Failed to duplicate summary string.");
			goto cleanup;
		}
	}

	handle_info("Updating debian/changelog via dch...");
	if (!path_exists("debian/control")) {
		free(changelog_msg);
		int ret = fallback_update_changelog(summary, bug_no);
		free(summary);
		return ret;
	}

	if (run_dch_append(changelog_msg) != 0) {
		handle_error(
			"dch command failed. Ensure 'devscripts' is installed.");
		goto cleanup;
	}

	handle_info("Successfully updated debian/changelog.");
	status = 0;

cleanup:
	if (patch_file != NULL) {
		CHECK_IO(fclose(patch_file));
	}
	free(summary);
	free(changelog_msg);
	return status;
}

/**
 * @brief Check the Debian Security Tracker for a given CVE ID.
 *
 * @param cve_id The CVE ID to check (e.g., "CVE-2023-12345").
 * @return int 0 if the CVE is found and processed successfully, -1 on error.
 */
int check_debian_cve(const char *cve_id)
{
	int status = -1;
	int pipefd[2];
	pid_t pid;
	FILE *stream = NULL;
	char *url = NULL;
	char *html = NULL;
	size_t html_len = 0;
	size_t html_cap = 16384;
	size_t bytes_read;
	int found_any = 0;

	char *buf = (char *)malloc(4096);
	if (buf == NULL) {
		handle_error("Failed to allocate copy buffer.");
		goto cleanup;
	}

	if ((cve_id == NULL) || (strncmp(cve_id, "CVE-", 4) != 0)) {
		handle_error(
			"Invalid CVE ID format (expected CVE-YYYY-NNNNN).");
		goto cleanup;
	}

	/* Construct tracker URL safely without literal string truncation */
	const char *host = "security-tracker.debian.org";
	size_t url_len = strlen("https://") + strlen(host) +
			 strlen("/tracker/") + strlen(cve_id) + 1;

	url = (char *)malloc(url_len);
	if (url == NULL) {
		handle_error("Failed to allocate memory for tracker URL.");
		goto cleanup;
	}
	CHECK_SNPRINTF(url, url_len, "https://%s/tracker/%s", host, cve_id);

	if (pipe(pipefd) == -1) {
		handle_error("Failed to create pipe for curl.");
		goto cleanup;
	}

	pid = fork();
	if (pid < 0) {
		handle_error("Failed to fork process for CVE check.");
		close(pipefd[0]);
		close(pipefd[1]);
		goto cleanup;
	}

	if (pid == 0) {
		if (ktul_apply_sandbox(SANDBOX_PROFILE_CVE_NET, NULL, NULL) !=
		    0) {
			_exit(EXIT_FAILURE);
		}
		char arg0[] = "curl";
		char arg1[] = "-sS";
		char arg2[] = "--fail";
		char *args[] = { arg0, arg1, arg2, url, NULL };

		close(pipefd[0]);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wanalyzer-fd-leak"
		if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
#pragma GCC diagnostic pop
			close(pipefd[1]);
			_exit(EXIT_FAILURE);
		}
		close(pipefd[1]);

		execvp(arg0, args);
		_exit(EXIT_FAILURE);
	}

	close(pipefd[1]);
	stream = fdopen(pipefd[0], "r");
	if (stream == NULL) {
		handle_error("Failed to open stream from curl output.");
		close(pipefd[0]);
		waitpid(pid, NULL, 0);
		goto cleanup;
	}

	html = (char *)malloc(html_cap);
	if (html == NULL) {
		handle_error("Failed to allocate memory for HTML buffer.");
		goto cleanup;
	}

	/* Read entire HTML response into dynamic buffer */
	while ((bytes_read = fread(buf, 1, sizeof(buf), stream)) > 0) {
		if (html_len + bytes_read + 1 > html_cap) {
			size_t new_cap = html_cap * 2;

			while (new_cap < html_len + bytes_read + 1) {
				new_cap *= 2;
			}

			char *tmp = realloc(html, new_cap);

			if (tmp == NULL) {
				handle_error(
					"Failed to allocate memory for HTML buffer.");
				goto cleanup;
			}
			html = tmp;
			html_cap = new_cap;
		}
		(void)memcpy(html + html_len, buf, bytes_read);
		html_len += bytes_read;

		if (bytes_read < sizeof(buf)) {
			break;
		}
	}

	html[html_len] = '\0';

	CHECK_IO(fclose(stream));
	stream = NULL;

	int wstatus;

	if (waitpid(pid, &wstatus, 0) == -1 || !WIFEXITED(wstatus) ||
	    WEXITSTATUS(wstatus) != 0) {
		handle_error(
			"Failed to fetch data from Debian Security Tracker.");
		goto cleanup;
	}

	handle_info("Querying Debian Security Tracker...");
	CHECK_IO(fprintf(
		stdout,
		"\n=== Debian Security Tracker: %s (source: linux) ===\n",
		cve_id));

	/* Find the first table containing /tracker/source-package/linux */
	char *linux_pos = strstr(html, "/tracker/source-package/linux\"");

	if (linux_pos != NULL) {
		const char *table_end = strstr(linux_pos, "</table>");
		char *cursor = linux_pos;
		const char *releases[] = { "bookworm", "trixie", "forky",
					   "sid" };

		while (cursor != NULL &&
		       (table_end == NULL || cursor < table_end)) {
			char *row_end = strstr(cursor, "</tr>");

			if (row_end == NULL ||
			    (table_end != NULL && row_end > table_end)) {
				break;
			}

			/* Temporarily null-terminate current <tr>...</tr> row */
			char saved = *row_end;
			*row_end = '\0';

			/* Stop if another source package starts in this table */
			if (cursor != linux_pos &&
			    strstr(cursor, "/tracker/source-package/") !=
				    NULL) {
				*row_end = saved;
				break;
			}

			for (size_t i = 0; i < 4; i++) {
				if (strstr(cursor, releases[i]) != NULL) {
					const char *state = "unknown";
					const char *label = releases[i];

					if (strstr(cursor, "(security)") !=
						    NULL &&
					    strcmp(releases[i], "bookworm") ==
						    0) {
						label = "bookworm-sec";
					} else if (strstr(cursor,
							  "(security)") !=
							   NULL &&
						   strcmp(releases[i],
							  "trixie") == 0) {
						label = "trixie-sec";
					}

					if (strstr(cursor,
						   "<td>vulnerable</td>") !=
					    NULL) {
						state = "VULNERABLE";
					} else if (strstr(cursor,
							  "<td>fixed</td>") !=
						   NULL) {
						state = "fixed";
					} else if (strstr(cursor,
							  "<td>not-affected</td>") !=
						   NULL) {
						state = "not-affected";
					}

					CHECK_IO(fprintf(stdout,
							 "  %-14s : %s\n",
							 label, state));
					found_any = 1;
					break;
				}
			}

			*row_end = saved;
			cursor = row_end + 5;
		}
	}

	if (!found_any) {
		CHECK_IO(fprintf(
			stdout,
			"  No 'linux' source package entries found for %s.\n",
			cve_id));
	}

	CHECK_IO(fprintf(
		stdout,
		"===========================================================\n\n"));
	status = 0;

cleanup:
	if (stream != NULL) {
		CHECK_IO(fclose(stream));
	}
	free(html);
	free(url);
	free(buf);
	return status;
}
