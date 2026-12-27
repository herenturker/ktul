/* SPDX-License-Identifier: MIT */
/*
 * File: src/input/input.h
 * Description: Input handling functions for ktul.
 */

#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>

extern char ***get_emailing_list(const char *input);
extern char *create_email_list(char ***input, uint32_t flags);
extern char *get_input(int argc, char **argv);
extern void free_emailing_list(char ***emailing_list);

#endif // INPUT_H
