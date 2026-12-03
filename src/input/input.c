/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/input/input.c
 * Description: Input handling functions for the program.
 */

#include "input.h"
#include "../handle/handle.h"
#include "../command/command.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

char ***get_emailing_list(const char *input)
{
    if (input == NULL)
    {
        handle_error("Invalid argument provided to get_emailing_list.");
        return NULL;
    }

    char ***emailing_list = malloc(2 * sizeof(*emailing_list));
    if (!emailing_list)
    {
        handle_error("Failed to allocate memory for emailing list.");
        return NULL;
    }

    char **maintainers = NULL;
    char **others = NULL;
    uint32_t m_count = 0;
    uint32_t o_count = 0;

    const char *line_start = input;

    while (*line_start != '\0')
    {
        const char *line_end = strchr(line_start, '\n');
        size_t line_len = line_end ? (size_t)(line_end - line_start) : strlen(line_start);

        const char *paren = memchr(line_start, '(', line_len);

        if (paren != NULL)
        {
            size_t addr_len = (size_t)(paren - line_start);
            while (addr_len > 0 && line_start[addr_len - 1] == ' ')
            {
                addr_len--;
            }

            char *addr = strndup(line_start, addr_len);

            size_t role_len = line_len - (size_t)(paren - line_start);
            char *role = strndup(paren, role_len);

            if (addr && role)
            {
                if (strcasestr(role, "maintainer") != NULL)
                {
                    char **tmp = realloc(maintainers, (m_count + 2) * sizeof(char *));
                    if (tmp)
                    {
                        maintainers = tmp;
                        maintainers[m_count++] = addr;
                        maintainers[m_count] = NULL;
                    }
                    else
                    {
                        free(addr);
                    }
                }
                else
                {
                    char **tmp = realloc(others, (o_count + 2) * sizeof(char *));
                    if (tmp)
                    {
                        others = tmp;
                        others[o_count++] = addr;
                        others[o_count] = NULL;
                    }
                    else
                    {
                        free(addr);
                    }
                }
            }
            else
            {
                free(addr);
            }
            free(role);
        }

        if (!line_end)
            break;
        line_start = line_end + 1;
    }

    emailing_list[0] = maintainers;
    emailing_list[1] = others;
    return emailing_list;
}

char *create_email_list(char ***input, uint32_t flags)
{
    if (input == NULL)
    {
        handle_error("Invalid argument provided to create_email_list.");
        return NULL;
    }

    char **maintainers = input[0];
    char **others = (flags & FLAG_NO_CC) ? NULL : input[1];

    const char *to_prefix = "--to=\"";
    const char *cc_prefix = "--cc=\"";
    const char *suffix = "\" \\\n";
    size_t to_prefix_len = strlen(to_prefix);
    size_t cc_prefix_len = strlen(cc_prefix);
    size_t suffix_len = strlen(suffix);
    size_t email_list_len = 1;

    if (maintainers)
    {
        for (size_t i = 0; maintainers[i] != NULL; ++i)
        {
            email_list_len += to_prefix_len + suffix_len + strlen(maintainers[i]);
        }
    }

    if (others)
    {
        for (size_t i = 0; others[i] != NULL; ++i)
        {
            email_list_len += cc_prefix_len + suffix_len + strlen(others[i]);
        }
    }

    char *email_list = malloc(email_list_len);
    if (email_list == NULL)
    {
        handle_error("Failed to allocate memory for email list.");
        return NULL;
    }

    char *cursor = email_list;

    if (maintainers)
    {
        for (size_t i = 0; maintainers[i] != NULL; ++i)
        {
            size_t address_len = strlen(maintainers[i]);
            memcpy(cursor, to_prefix, to_prefix_len);
            cursor += to_prefix_len;
            memcpy(cursor, maintainers[i], address_len);
            cursor += address_len;
            memcpy(cursor, suffix, suffix_len);
            cursor += suffix_len;
        }
    }

    if (others)
    {
        for (size_t i = 0; others[i] != NULL; ++i)
        {
            size_t address_len = strlen(others[i]);
            memcpy(cursor, cc_prefix, cc_prefix_len);
            cursor += cc_prefix_len;
            memcpy(cursor, others[i], address_len);
            cursor += address_len;
            memcpy(cursor, suffix, suffix_len);
            cursor += suffix_len;
        }
    }

    *cursor = '\0';

    return email_list;
}

char *get_input(int argc, char **argv)
{
    if (argc < 2 || argv == NULL)
    {
        handle_error("Invalid arguments provided to get_input.");
        return NULL;
    }

    size_t total_len = 1;
    for (int i = 1; i < argc; i++)
    {
        total_len += strlen(argv[i]) + (i < argc - 1 ? 1 : 0);
    }

    char *result = malloc(total_len);
    if (result == NULL)
    {
        return NULL;
    }

    char *cursor = result;
    for (int i = 1; i < argc; i++)
    {
        size_t argument_len = strlen(argv[i]);
        memcpy(cursor, argv[i], argument_len);
        cursor += argument_len;
        if (i < argc - 1)
        {
            *cursor++ = ' ';
        }
    }
    *cursor = '\0';

    return result;
}

void free_emailing_list(char ***emailing_list)
{
    if (emailing_list == NULL)
    {
        return;
    }

    for (size_t i = 0; i < 2; ++i)
    {
        if (emailing_list[i] != NULL)
        {
            for (size_t j = 0; emailing_list[i][j] != NULL; ++j)
            {
                free(emailing_list[i][j]);
            }
            free((void *)emailing_list[i]);
        }
    }

    free((void *)emailing_list);
}
