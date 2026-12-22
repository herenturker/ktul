/* SPDX-License-Identifier: MIT */
/*
 * Copyright (c) 2026 Habil Eren Türker
 * File: src/include/colors.h
 * Description: Color codes for terminal output.
 */

#ifndef COLORS_H
#define COLORS_H

#include <stdio.h>
#include <unistd.h>

/* Reset */
#define ANSI_RESET "\033[0m"

/* Regular Colors */
#define ANSI_BLACK "\033[0;30m"
#define ANSI_RED "\033[0;31m"
#define ANSI_GREEN "\033[0;32m"
#define ANSI_YELLOW "\033[0;33m"
#define ANSI_BLUE "\033[0;34m"
#define ANSI_MAGENTA "\033[0;35m"
#define ANSI_CYAN "\033[0;36m"
#define ANSI_WHITE "\033[0;37m"

/* Bold Colors */
#define ANSI_BOLD_BLACK "\033[1;30m"
#define ANSI_BOLD_RED "\033[1;31m"
#define ANSI_BOLD_GREEN "\033[1;32m"
#define ANSI_BOLD_YELLOW "\033[1;33m"
#define ANSI_BOLD_BLUE "\033[1;34m"
#define ANSI_BOLD_MAGENTA "\033[1;35m"
#define ANSI_BOLD_CYAN "\033[1;36m"
#define ANSI_BOLD_WHITE "\033[1;37m"

/**
 * @brief Pick the appropriate color code based on whether the output is a terminal.
 *
 * @param fd The file descriptor (e.g., STDOUT_FILENO or STDERR_FILENO).
 * @param ansi_code The ANSI color code to use if the output is a terminal.
 * @return const char* The ANSI color code if the output is a terminal, otherwise an empty string.
 */
static inline const char *color_pick(int fd, const char *ansi_code)
{
	return isatty(fd) ? ansi_code : "";
}

#endif /* COLORS_H */
