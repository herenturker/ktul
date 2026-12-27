// SPDX-License-Identifier: MIT
/*
 * File: src/handle/handle.c
 * Description: Handle functions for ktul.
 */

#include "handle.h"
#include "../include/colors.h"

#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Handle an error message and terminate the program.
 *
 * @param message The error message to display.
 * Exits the program with a failure status after displaying the error message.
 *
 * @attention Caller is responsible for exit.
 */
void handle_error(const char *message)
{
	const char *red = color_pick(STDERR_FILENO, ANSI_BOLD_RED);
	const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

	if (message == NULL) {
		message = "(null message)";
	}

	(void)fprintf(stderr, "%s(ktul) [ERROR]:%s %s\n", red, reset, message);
}

/**
 * @brief Handle a warning message.
 *
 * @param message The warning message to display.
 */
void handle_warning(const char *message)
{
	const char *yellow = color_pick(STDERR_FILENO, ANSI_BOLD_YELLOW);
	const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

	if (message == NULL) {
		message = "(null message)";
	}

	(void)fprintf(stderr, "%s(ktul) [WARNING]:%s %s\n", yellow, reset,
		      message);
}

/**
 * @brief Handle an informational message.
 *
 * @param message The informational message to display.
 */
void handle_info(const char *message)
{
	const char *blue = color_pick(STDERR_FILENO, ANSI_BOLD_BLUE);
	const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

	if (message == NULL) {
		message = "(null message)";
	}

	(void)(fprintf(stderr, "%s(ktul) [INFO]:%s %s\n", blue, reset,
		       message));
}

/**
 * @brief Handle a debug message.
 *
 * @param message The debug message to display.
 */
void handle_debug(const char *message)
{
	const char *magenta = color_pick(STDERR_FILENO, ANSI_BOLD_MAGENTA);
	const char *reset = color_pick(STDERR_FILENO, ANSI_RESET);

	if (message == NULL) {
		message = "(null message)";
	}

	(void)(fprintf(stderr, "%s(ktul) [DEBUG]:%s %s\n", magenta, reset,
		       message));
}

/**
 * @brief Handle a success message.
 *
 * @param message The success message to display.
 */
void handle_success(const char *message)
{
	const char *green = color_pick(STDOUT_FILENO, ANSI_BOLD_GREEN);
	const char *reset = color_pick(STDOUT_FILENO, ANSI_RESET);

	if (message == NULL) {
		message = "(null message)";
	}

	(void)(fprintf(stdout, "%s(ktul) [SUCCESS]:%s %s\n", green, reset,
		       message));
}

/**
 * @brief Prompt the user with a question and read their input.
 *
 * @param message The question to display to the user.
 * @return char* The user's input as a string. NULL on error.
 * @important The caller is responsible for freeing the returned string.
 */
char *handle_question(const char *message)
{
	const char *cyan = color_pick(STDOUT_FILENO, ANSI_BOLD_CYAN);
	const char *reset = color_pick(STDOUT_FILENO, ANSI_RESET);

	if (message == NULL) {
		message = "(null message)";
	}

	(void)(fprintf(stdout, "%s(ktul) [QUESTION]:%s %s", cyan, reset,
		       message));
	char *line = NULL;
	size_t len = 0;

	if (getline(&line, &len, stdin) == -1) {
		free(line);
		return NULL;
	}
	return line;
}
