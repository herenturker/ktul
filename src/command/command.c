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
