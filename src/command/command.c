/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/command/command.c
 * Description: Command handling functions for the program.
 */

#include "command.h"
#include "../handle/handle.h"
#include "../config/config.h"
#include "../include/utils.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

const char *command_git = "git send-email \\\n";

const char *default_virtual_configuration =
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

const char *virtual_testing_flags =
	"-machine q35,accel=kvm\n"
	"-cpu host\n"
	"-initrd initramfs.cpio.gz\n"
	"-append \"console=ttyS0 nokaslr panic=-1 oops=panic\"\n"
	"-nographic\n"
	"-no-reboot\n"
	"-snapshot\n"
	"-device virtio-rng-pci";

struct cmd_flag {
	uint32_t bit;
	const char *str;
};

static const struct cmd_flag send_flags[] = {
	{ FLAG_ANNOTATE, "--annotate \\\n" },
	{ FLAG_DRY_RUN, "--dry-run \\\n" },
	{ FLAG_CONFIRM, "--confirm=always \\\n" }
};

#define NUM_SEND_FLAGS (ARRAY_SIZE(send_flags))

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

char *create_email_send_command(const char *email_list, const char *file,
				uint32_t flags)
{
	if (!email_list || !file) {
		handle_error(
			"Invalid arguments provided to create_email_send_command.");
		return NULL;
	}

	size_t total_len =
		strlen(command_git) + strlen(email_list) + strlen(file) + 1;

	for (size_t i = 0; i < NUM_SEND_FLAGS; i++) {
		if (flags & send_flags[i].bit)
			total_len += strlen(send_flags[i].str);
	}

	char *full_command = malloc(total_len);

	if (!full_command) {
		handle_error("Failed to allocate memory for full command.");
		return NULL;
	}

	char *cursor = full_command;
	size_t part_len = strlen(command_git);

	memcpy(cursor, command_git, part_len);
	cursor += part_len;
	for (size_t i = 0; i < NUM_SEND_FLAGS; i++) {
		if (flags & send_flags[i].bit) {
			part_len = strlen(send_flags[i].str);
			memcpy(cursor, send_flags[i].str, part_len);
			cursor += part_len;
		}
	}

	part_len = strlen(email_list);
	memcpy(cursor, email_list, part_len);
	cursor += part_len;
	part_len = strlen(file);
	memcpy(cursor, file, part_len);
	cursor += part_len;
	*cursor = '\0';

	return full_command;
}

char *get_recipients_command(const char *config_path, const char *filepath,
			     uint32_t flags)
{
	if (!(flags & FLAG_GET_RECIPIENTS))
		return NULL;

	return build_script_command(config_path, filepath,
				    "MAINTAINER_PATH=", NULL);
}

char *check_patch_command(const char *config_path, const char *filepath,
			  uint32_t flags)
{
	if (!(flags & FLAG_CHECKPATCH))
		return NULL;

	return build_script_command(config_path, filepath, "CHECKPATCH_PATH=",
				    "--strict --codespell --subjective");
}
int run_virtual_testing_command(const char *config_path, uint32_t flags)
{
	if (!(flags & FLAG_VIRTUAL_TESTING))
		return 0;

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
		fprintf(stdout, "%s\n", default_virtual_configuration);

		proceed = handle_question(
			"Do you want to proceed with this configuration? (Press Enter to continue or Ctrl+C to cancel): ");
		if (proceed == NULL) {
			handle_error(
				"Failed to get user input for proceeding with default virtual configuration.");
			goto cleanup;
		}

		if (run_command_with_pid(default_virtual_configuration, NULL) !=
		    0) {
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
			if (script_file_path)
				trim(script_file_path);
			break;
		}
	}
	fclose(script_file);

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
	if (atoi(cpu_count) <= 0) {
		handle_error("CPU count must be a positive integer.");
		goto cleanup;
	}

	size_t cmd_len = strlen(script_file_path) + strlen(filepath) +
			 strlen(memory_size) + strlen(cpu_count) +
			 strlen(virtual_testing_flags) + 64;

	custom_virtual_configuration = malloc(cmd_len);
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

		memcpy(cursor, parts[i], part_len);
		cursor += part_len;
	}
	*cursor = '\0';

	handle_info("Custom virtual testing configuration:");
	fprintf(stdout, "%s\n", custom_virtual_configuration);

	ans = handle_question(
		"Do you want to proceed with this custom configuration? (Press Enter to continue or Ctrl+C to cancel): ");
	if (ans == NULL) {
		handle_error(
			"Failed to get user input for proceeding with custom virtual configuration.");
		goto cleanup;
	}

	int ret = run_command_with_pid(custom_virtual_configuration, NULL);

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

int run_deb_pkg_management_command(const char *config_path, ktul_opts *opts)
{
	if (config_path == NULL || opts == NULL) {
		handle_error(
			"Invalid arguments provided to run_deb_pkg_management_command.");
		return -1;
	}

	if (opts->flags & FLAG_DEP3 || opts->flags & FLAG_BUG) {
		int ret = apply_dep3_header(
			opts->output_path, opts->dep3_origin, opts->debian_bug);
		if (ret != 0) {
			handle_error("Failed to run dep3 command.");
			return ret;
		}
	}

	if (opts->flags & FLAG_CVE_CHECK) {
		int ret = check_debian_cve(opts->cve_id);
		if (ret != 0) {
			handle_error("Failed to run cve-check command.");
			return ret;
		}
	}

	if (opts->flags & FLAG_QUILT_IMPORT) {
		int ret = import_patch_to_quilt(opts->output_path);
		if (ret != 0) {
			handle_error("Failed to run quilt-import command.");
			return ret;
		}
	}

	if (opts->flags & FLAG_CHANGELOG) {
		int ret = update_debian_changelog(opts->output_path,
						  opts->debian_bug);
		if (ret != 0) {
			handle_error("Failed to run changelog command.");
			return ret;
		}
	}

	return 0;
}

int apply_dep3_header(const char *patch_path, const char *origin_arg,
		      const char *bug_no)
{
}

int import_patch_to_quilt(const char *patch_path)
{
}

int update_debian_changelog(const char *patch_path, const char *bug_no)
{
}

int check_debian_cve(const char *cve_id)
{
}