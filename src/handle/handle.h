/* SPDX-License-Identifier: MIT */
/*
 * File: src/handle/handle.h
 * Description: Handle functions for ktul.
 */

#ifndef HANDLE_H
#define HANDLE_H

_Noreturn void handle_error(const char *message);
void handle_warning(const char *message);
void handle_info(const char *message);
void handle_debug(const char *message);
void handle_success(const char *message);
char *handle_question(const char *message);

#endif // HANDLE_H
