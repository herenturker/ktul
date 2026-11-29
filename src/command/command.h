/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/command/command.h
 * Description: Command handling functions for the program.
 */

#ifndef COMMAND_H
#define COMMAND_H

extern const char *command_git;
extern const char *command_flag_annotate;

char *create_email_send_command(
    const char *email_list,
    const char *file,
    const char *flags);

char *get_recipients_command(const char *input);
char *check_patch_command(const char *patch_file);

#endif // COMMAND_H