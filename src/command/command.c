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

struct cmd_flag
{
    uint32_t bit;
    const char *str;
};

static const struct cmd_flag send_flags[] = {
    {FLAG_ANNOTATE, "--annotate \\\n"},
    {FLAG_DRY_RUN, "--dry-run \\\n"},
    {FLAG_CONFIRM, "--confirm=always \\\n"}};

#define NUM_SEND_FLAGS (sizeof(send_flags) / sizeof(send_flags[0]))

static char *build_script_command(const char *config_path, const char *filepath, const char *key, const char *extra_args)
{
    if (filepath == NULL || config_path == NULL)
    {
        handle_error("Invalid argument provided.");
        return NULL;
    }

    FILE *file = fopen(filepath, "r");
    if (file == NULL)
    {
        handle_error("Failed to open patch file for reading.");
        return NULL;
    }
    fclose(file);

    FILE *script_file = fopen(config_path, "r");
    if (script_file == NULL)
    {
        handle_error("Cannot open .ktulconfig file.");
        return NULL;
    }

    char line[LINE_BUF_SIZE];
    char *script_file_path = NULL;
    size_t key_len = strlen(key);

    while (fgets(line, sizeof(line), script_file))
    {
        trim(line);
        if (strncmp(line, key, key_len) == 0)
        {
            free(script_file_path);
            script_file_path = strdup(line + key_len);
            break;
        }
    }

    fclose(script_file);

    if (script_file_path == NULL)
    {
        handle_error("Script path not found in .ktulconfig.");
        return NULL;
    }

    size_t extra_len = (extra_args && extra_args[0] != '\0') ? strlen(extra_args) + 1 : 0;
    size_t command_len = strlen(script_file_path) + extra_len + strlen(filepath) + 2;
    char *command = malloc(command_len);
    if (command == NULL)
    {
        free(script_file_path);
        handle_error("Failed to allocate memory for command.");
        return NULL;
    }

    if (extra_len > 0)
        snprintf(command, command_len, "%s %s %s", script_file_path, extra_args, filepath);
    else
        snprintf(command, command_len, "%s %s", script_file_path, filepath);

    free(script_file_path);
    trim(command);
    return command;
}

char *create_email_send_command(const char *email_list, const char *file, uint32_t flags)
{
    if (!email_list || !file)
    {
        handle_error("Invalid arguments provided to create_email_send_command.");
        return NULL;
    }

    size_t total_len = strlen(command_git) + strlen(email_list) + strlen(file) + 1;

    for (size_t i = 0; i < NUM_SEND_FLAGS; i++)
    {
        if (flags & send_flags[i].bit)
            total_len += strlen(send_flags[i].str);
    }

    char *full_command = malloc(total_len);
    if (!full_command)
    {
        handle_error("Failed to allocate memory for full command.");
        return NULL;
    }

    strcpy(full_command, command_git);
    for (size_t i = 0; i < NUM_SEND_FLAGS; i++)
    {
        if (flags & send_flags[i].bit)
            strcat(full_command, send_flags[i].str);
    }

    strcat(full_command, email_list);
    strcat(full_command, file);

    return full_command;
}

char *get_recipients_command(const char *config_path, const char *filepath, uint32_t flags)
{
    if (!(flags & FLAG_GET_RECIPIENTS))
        return NULL;

    return build_script_command(config_path, filepath, "MAINTAINER_PATH=", NULL);
}

char *check_patch_command(const char *config_path, const char *filepath, uint32_t flags)
{
    if (!(flags & FLAG_CHECKPATCH))
        return NULL;

    return build_script_command(config_path, filepath, "CHECKPATCH_PATH=", "--strict --codespell --subjective");
}

int run_virtual_testing_command(const char *config_path, uint32_t flags)
{
    if (!(flags & FLAG_VIRTUAL_TESTING))
        return 0;

    if (config_path == NULL)
    {
        handle_error("Invalid config path provided for virtual testing.");
        return -1;
    }

    // char *virtual_test_cmd = NULL;
    char *filepath = NULL;
    char *memory_size = NULL;
    char *cpu_count = NULL;

    while (1)
    {
        // Prompt user for kernel image path, memory size, and CPU count
        filepath = handle_question("Running virtual testing for the kernel image: ");
        if (filepath == NULL || strlen(filepath) == 0)
        {
            handle_error("Invalid kernel image path provided.");
            return -1;
        }

        memory_size = handle_question("Enter memory size for the virtual machine (e.g., 512M, 1G): ");
        if (memory_size == NULL || strlen(memory_size) == 0)
        {
            handle_error("Invalid memory size provided.");
            free(filepath);
            free(memory_size);
            return -1;
        }

        cpu_count = handle_question("Enter number of CPUs for the virtual machine: ");
        if (cpu_count == NULL || strlen(cpu_count) == 0)
        {
            handle_error("Invalid CPU count provided.");
            free(filepath);
            free(memory_size);
            free(cpu_count);
            return -1;
        }

        /*
        if (virtual_test_cmd == NULL)
        {
            handle_error("Failed to build virtual testing command.");
            return -1;
        }

        int ret = run_command_with_pid(virtual_test_cmd, NULL);
        free(virtual_test_cmd);

        if (ret != 0)
        {
            handle_error("Virtual testing command failed.");
            return ret;
        }
        else
        {
            handle_success("Virtual testing completed successfully.");
            break;
        }
        */
        fprintf(stdout, "Test parameteres: \nKernel Image: %s, Memory Size: %s, CPU Count: %s\n", filepath, memory_size, cpu_count);
        free(filepath);
        free(memory_size);
        free(cpu_count);
        break;
    }

    return 0;
}