/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/handle/handle.c
 * Description: Handle functions for the program.
 */

#include "handle.h"
#include "../include/colors.h"
#include <stdio.h>
#include <stdlib.h>

void handle_error(const char *message)
{
    const char *red = color_pick(STDERR_FILENO, ANSI_BOLD_RED);
    const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

    fprintf(stderr, "%sktul ERROR:%s %s\n", red, reset, message);
    exit(EXIT_FAILURE);
}

void handle_warning(const char *message)
{
    const char *yellow = color_pick(STDERR_FILENO, ANSI_BOLD_YELLOW);
    const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

    fprintf(stderr, "%sktul WARNING:%s %s\n", yellow, reset, message);
}

void handle_info(const char *message)
{
    const char *blue = color_pick(STDERR_FILENO, ANSI_BOLD_BLUE);
    const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

    fprintf(stderr, "%sktul INFO:%s %s\n", blue, reset, message);
}

void handle_debug(const char *message)
{
    const char *magenta = color_pick(STDERR_FILENO, ANSI_BOLD_MAGENTA);
    const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

    fprintf(stderr, "%sktul DEBUG:%s %s\n", magenta, reset, message);
}

void handle_success(const char *message)
{
    const char *green = color_pick(STDOUT_FILENO, ANSI_BOLD_GREEN);
    const char *reset = color_pick(STDOUT_FILENO, ANSI_RESET);

    fprintf(stdout, "%sktul SUCCESS:%s %s\n", green, reset, message);
}
