/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/config/config.c
 * Description: Configuration handling functions for the program.
 */

#include "config.h"
#include "../handle/handle.h"
#include "../include/utils.h"
#include <stdio.h>

int save_config(const char *filepath, const KtulConfig *cfg)
{
    if (filepath == NULL || cfg == NULL)
    {
        handle_error("Invalid arguments provided to save_config.");
        return -1;
    }

    FILE *file = fopen(filepath, "w");
    if (file == NULL)
    {
        handle_error("Failed to open config file for writing.");
        return -1;
    }

    fprintf(file, "PATCH_DIR=%s\n", cfg->patch_dir);
    fprintf(file, "CHECKPATCH_PATH=%s\n", cfg->checkpatch_path);
    fprintf(file, "MAINTAINER_PATH=%s\n", cfg->maintainer_path);
    fprintf(file, "DEFAULT_TEXT_EDITOR=%s\n", cfg->default_text_editor);
    fprintf(file, "DEFAULT_VIRTUAL_TESTER=%s\n", cfg->default_virtual_tester);

    fclose(file);
    return 0;
}

int load_config(const char *filepath, KtulConfig *cfg)
{
    if (filepath == NULL || cfg == NULL)
    {
        handle_error("Invalid arguments provided to load_config.");
        return -1;
    }

    snprintf(cfg->patch_dir, MAX_PATH_LEN, "./patches");
    snprintf(cfg->checkpatch_path, MAX_PATH_LEN, "./scripts/checkpatch.pl");
    snprintf(cfg->maintainer_path, MAX_PATH_LEN, "./scripts/get_maintainer.pl");
    snprintf(cfg->default_text_editor, MAX_PATH_LEN, "nano");
    snprintf(cfg->default_virtual_tester, MAX_PATH_LEN, "qemu-system-x86_64");

    FILE *file = fopen(filepath, "r");
    if (file == NULL)
    {
        return -1;
    }

    char line[LINE_BUF_SIZE];
    while (fgets(line, sizeof(line), file))
    {
        trim(line);
        if (strncmp(line, "PATCH_DIR=", 10) == 0)
        {
            snprintf(cfg->patch_dir, MAX_PATH_LEN, "%s", line + 10);
        }
        else if (strncmp(line, "CHECKPATCH_PATH=", 16) == 0)
        {
            snprintf(cfg->checkpatch_path, MAX_PATH_LEN, "%s", line + 16);
        }
        else if (strncmp(line, "MAINTAINER_PATH=", 16) == 0)
        {
            snprintf(cfg->maintainer_path, MAX_PATH_LEN, "%s", line + 16);
        }
        else if (strncmp(line, "DEFAULT_TEXT_EDITOR=", 20) == 0)
        {
            snprintf(cfg->default_text_editor, MAX_PATH_LEN, "%s", line + 20);
        }
        else if (strncmp(line, "DEFAULT_VIRTUAL_TESTER=", 23) == 0)
        {
            snprintf(cfg->default_virtual_tester, MAX_PATH_LEN, "%s", line + 23);
        }
    }

    fclose(file);
    return 0;
}
