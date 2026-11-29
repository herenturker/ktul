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
    size_t email_list_len = 1;

    const char *to_prefix = "--to=\"";
    const char *cc_prefix = "--cc=\"";
    const char *suffix = "\" \\\n";
    size_t extra_len = strlen(to_prefix) + strlen(suffix);

    if (maintainers)
    {
        for (size_t i = 0; maintainers[i] != NULL; ++i)
        {
            email_list_len += extra_len + strlen(maintainers[i]);
        }
    }

    if (others)
    {
        for (size_t i = 0; others[i] != NULL; ++i)
        {
            email_list_len += extra_len + strlen(others[i]);
        }
    }

    char *email_list = malloc(email_list_len);
    if (email_list == NULL)
    {
        handle_error("Failed to allocate memory for email list.");
        return NULL;
    }

    email_list[0] = '\0';

    if (maintainers)
    {
        for (size_t i = 0; maintainers[i] != NULL; ++i)
        {
            strcat(email_list, to_prefix);
            strcat(email_list, maintainers[i]);
            strcat(email_list, suffix);
        }
    }

    if (others)
    {
        for (size_t i = 0; others[i] != NULL; ++i)
        {
            strcat(email_list, cc_prefix);
            strcat(email_list, others[i]);
            strcat(email_list, suffix);
        }
    }

    return email_list;
}

char *get_input(int argc, char **argv)
{
    if (argc < 2 || argv == NULL)
    {
        handle_error("Invalid arguments provided to get_input.");
        return NULL;
    }

    size_t total_len = 0;
    for (int i = 1; i < argc; i++)
    {
        total_len += strlen(argv[i]) + 1;
    }

    char *result = malloc(total_len);
    if (result == NULL)
    {
        return NULL;
    }

    result[0] = '\0';
    for (int i = 1; i < argc; i++)
    {
        strcat(result, argv[i]);
        if (i < argc - 1)
        {
            strcat(result, " ");
        }
    }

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
            free(emailing_list[i]);
        }
    }

    free(emailing_list);
}
