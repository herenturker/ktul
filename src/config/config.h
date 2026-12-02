/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/config/config.h
 * Description: Configuration handling functions and structs for the program.
 */

#ifndef CONFIG_H
#define CONFIG_H

#define MAX_PATH_LEN 512
#define LINE_BUF_SIZE 1024

typedef struct
{
    char patch_dir[MAX_PATH_LEN];
    char checkpatch_path[MAX_PATH_LEN];
    char maintainer_path[MAX_PATH_LEN];
    char default_text_editor[MAX_PATH_LEN];
    char default_virtual_tester[MAX_PATH_LEN];
} KtulConfig;

int save_config(const char *filepath, const KtulConfig *cfg);
int load_config(const char *filepath, KtulConfig *cfg);

#endif // CONFIG_H