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

    fprintf(file, "patch_dir=%s\n", cfg->patch_dir);
    fprintf(file, "checkpatch_path=%s\n", cfg->checkpatch_path);
    fprintf(file, "maintainer_path=%s\n", cfg->maintainer_path);
    fprintf(file, "default_text_editor=%s\n", cfg->default_text_editor);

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

    FILE *file = fopen(filepath, "r");
    if (file == NULL)
    {
        return -1;
    }

    char line[LINE_BUF_SIZE];
    while (fgets(line, sizeof(line), file))
    {
        trim(line);
        if (strncmp(line, "patch_dir=", 10) == 0)
        {
            snprintf(cfg->patch_dir, MAX_PATH_LEN, "%s", line + 10);
        }
        else if (strncmp(line, "checkpatch_path=", 16) == 0)
        {
            snprintf(cfg->checkpatch_path, MAX_PATH_LEN, "%s", line + 16);
        }
        else if (strncmp(line, "maintainer_path=", 16) == 0)
        {
            snprintf(cfg->maintainer_path, MAX_PATH_LEN, "%s", line + 16);
        }
        else if (strncmp(line, "default_text_editor=", 20) == 0)
        {
            snprintf(cfg->default_text_editor, MAX_PATH_LEN, "%s", line + 20);
        }
    }

    fclose(file);
    return 0;
}
