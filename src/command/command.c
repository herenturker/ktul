/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/command/command.c
 * Description: Command handling functions for the program.
 */

#include "command.h"
#include "../handle/handle.h"
#include <stdlib.h>
#include <string.h>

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

char *get_recipients_command(const char *input)
{
    if (input == NULL)
    {
        handle_error("Invalid argument provided to get_recipients_command.");
        return NULL;
    }
}

char *check_patch_command(const char *patch_file)
{
    if (patch_file == NULL)
    {
        handle_error("Invalid argument provided to check_patch_command.");
        return NULL;
    }
}