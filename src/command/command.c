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

const char *command_git = "git send-email \\\n";
const char *command_flag_annotate = "--annotate \\\n";

char *create_email_send_command(const char *email_list, const char *file, const char *flags)
{
    if (email_list == NULL || file == NULL || flags == NULL)
    {
        handle_error("Invalid arguments provided to create_email_send_command.");
        return NULL;
    }

    size_t total_len = strlen(command_git) + strlen(email_list) + 1 + strlen(file) + 1;

    for (size_t i = 0; flags[i] != '\0'; ++i)
    {
        switch (flags[i])
        {
        case 'a':
            total_len += strlen(command_flag_annotate);
            break;
        default:
            return NULL;
        }
    }

    char *full_command = malloc(total_len);
    if (full_command == NULL)
    {
        handle_error("Failed to allocate memory for full command.");
        return NULL;
    }

    strcpy(full_command, command_git);

    for (size_t i = 0; flags[i] != '\0'; ++i)
    {
        switch (flags[i])
        {
        case 'a':
            strcat(full_command, command_flag_annotate);
            break;
        }
    }

    strcat(full_command, email_list);
    strcat(full_command, " ");
    strcat(full_command, file);

    return full_command;
}

char *get_recipients_command(const char *config_path, const char *filepath)
{
    if (filepath == NULL)
    {
        handle_error("Invalid argument provided to get_recipients_command.");
        return NULL;
    }

    FILE *file = fopen(filepath, "r");
    if (file == NULL)
    {
        handle_error("Failed to open patch file for reading.");
        return NULL;
    }

    FILE *script_file = fopen(config_path, "r");
    if (script_file == NULL)
    {
        handle_error("Cannot open .ktulconfig file.");
        return NULL;
    }

    char line[LINE_BUF_SIZE];
    char *script_file_path = NULL;

    while (fgets(line, sizeof(line), script_file))
    {
        trim(line);
        if (strncmp(line, "MAINTAINER_PATH=", 16) == 0)
        {
            script_file_path = (char *)malloc(sizeof(line));
            snprintf(script_file_path, MAX_PATH_LEN, "%s", line + 16);
        }
    }

    fclose(file);
    fclose(script_file);

    if (script_file_path == NULL)
    {
        handle_error("MAINTAINER_PATH not found in .ktulconfig.");
        return NULL;
    }

    size_t script_len = strlen(script_file_path);
    size_t filepath_len = strlen(filepath);

    size_t command_len = script_len + filepath_len + 2; // +2 for space and null terminator
    char *command = malloc(command_len);
    if (command == NULL)
    {
        handle_error("Failed to allocate memory for get_recipients_command.");
        return NULL;
    }

    snprintf(command, command_len, "%s %s", script_file_path, filepath);
    free(script_file_path);
    trim(command);
    return command;
}

char *check_patch_command(const char *config_path, const char *filepath)
{
    if (filepath == NULL)
    {
        handle_error("Invalid argument provided to check_patch_command.");
        return NULL;
    }

    FILE *file = fopen(filepath, "r");
    if (file == NULL)
    {
        handle_error("Failed to open patch file for reading.");
        return NULL;
    }

    FILE *script_file = fopen(config_path, "r");
    if (script_file == NULL)
    {
        handle_error("Cannot open .ktulconfig file.");
        return NULL;
    }

    char line[LINE_BUF_SIZE];
    char *script_file_path = NULL;

    while (fgets(line, sizeof(line), script_file))
    {
        trim(line);
        if (strncmp(line, "CHECKPATCH_PATH=", 16) == 0)
        {
            script_file_path = (char *)malloc(sizeof(line));
            snprintf(script_file_path, MAX_PATH_LEN, "%s", line + 16);
        }
    }

    fclose(file);
    fclose(script_file);

    if (script_file_path == NULL)
    {
        handle_error("CHECKPATCH_PATH not found in .ktulconfig.");
        return NULL;
    }

    size_t script_len = strlen(script_file_path);
    size_t filepath_len = strlen(filepath);

    size_t command_len = script_len + filepath_len + 2; // +2 for space and null terminator
    char *command = malloc(command_len);
    if (command == NULL)
    {
        handle_error("Failed to allocate memory for check_patch_command.");
        return NULL;
    }

    snprintf(command, command_len, "%s %s", script_file_path, filepath);
    free(script_file_path);
    trim(command);
    return command;
}