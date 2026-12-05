/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/input/input.h
 * Description: Input handling functions for the program.
 */

#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>

char ***get_emailing_list(const char *input);
char *create_email_list(char ***input, uint32_t flags);
char *get_input(int argc, char **argv);
void free_emailing_list(char ***emailing_list);

#endif // INPUT_H
