/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/command/command.h
 * Description: Command handling functions for the program.
 */

#ifndef COMMAND_H
#define COMMAND_H

#include <stdint.h>

extern const char *command_git;

#define FLAG_ANNOTATE (1U << 0)        // -a / --annotate
#define FLAG_DRY_RUN (1U << 1)         // -d / --dry-run
#define FLAG_NO_CC (1U << 2)           // -n / --no-cc
#define FLAG_CONFIRM (1U << 3)         // -c / --confirm
#define FLAG_CHECKPATCH (1U << 4)      // -p / --checkpatch
#define FLAG_GET_RECIPIENTS (1U << 5)  // -r / --get-recipients
#define FLAG_HELP (1U << 6)            // -h / --help
#define FLAG_VERSION (1U << 7)         // -v / --version
#define FLAG_VIRTUAL_TESTING (1U << 8) // -t / --test

char *create_email_send_command(
    const char *email_list,
    const char *file,
    uint32_t flags);

char *get_recipients_command(const char *config_path, const char *filepath, uint32_t flags);
char *check_patch_command(const char *config_path, const char *filepath, uint32_t flags);
int run_virtual_testing_command(const char *config_path, uint32_t flags);

#endif // COMMAND_H