/* SPDX-License-Identifier: MIT */
/*
 * File: src/handle/handle.h
 * Description: Handle functions for ktul.
 */

#ifndef HANDLE_H
#define HANDLE_H

extern void handle_error(const char *message);
extern void handle_warning(const char *message);
extern void handle_info(const char *message);
extern void handle_debug(const char *message);
extern void handle_success(const char *message);
extern char *handle_question(const char *message);

#endif // HANDLE_H
