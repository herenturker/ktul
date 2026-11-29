/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/include/utils.h
 * Description: Utility functions for the program.
 */

#ifndef UTILS_H
#define UTILS_H

#include <ctype.h>
#include <string.h>

static inline void trim(char *str)
{
    char *end;
    while (isspace((unsigned char)*str))
        str++;
    if (*str == 0)
        return;

    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end))
        end--;
    end[1] = '\0';
}

#endif // UTILS_H