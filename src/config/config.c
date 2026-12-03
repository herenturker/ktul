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
#include <string.h>

static void copy_config_value(char destination[MAX_PATH_LEN], const char *source)
{
    size_t length = strlen(source);
    if (length >= MAX_PATH_LEN)
    {
        handle_warning("Config value exceeds maximum path length; truncating.");
        length = MAX_PATH_LEN - 1;
    }

    memcpy(destination, source, length);
    destination[length] = '\0';
}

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

    copy_config_value(cfg->patch_dir, "./patches");
    copy_config_value(cfg->checkpatch_path, "./scripts/checkpatch.pl");
    copy_config_value(cfg->maintainer_path, "./scripts/get_maintainer.pl");
    copy_config_value(cfg->default_text_editor, "nano");
    copy_config_value(cfg->default_virtual_tester, "qemu-system-x86_64");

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
            copy_config_value(cfg->patch_dir, line + 10);
        }
        else if (strncmp(line, "CHECKPATCH_PATH=", 16) == 0)
        {
            copy_config_value(cfg->checkpatch_path, line + 16);
        }
        else if (strncmp(line, "MAINTAINER_PATH=", 16) == 0)
        {
            copy_config_value(cfg->maintainer_path, line + 16);
        }
        else if (strncmp(line, "DEFAULT_TEXT_EDITOR=", 20) == 0)
        {
            copy_config_value(cfg->default_text_editor, line + 20);
        }
        else if (strncmp(line, "DEFAULT_VIRTUAL_TESTER=", 23) == 0)
        {
            copy_config_value(cfg->default_virtual_tester, line + 23);
        }
    }

    fclose(file);
    return 0;
}
