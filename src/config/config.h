/* SPDX-License-Identifier: MIT */
/*
 * File: src/config/config.h
 * Description: Configuration handling functions and structs for ktul.
 */

#ifndef CONFIG_H
#define CONFIG_H

#define MAX_PATH_LEN 512
#define LINE_BUF_SIZE 1024

/**
 * @brief Structure to hold configuration values for ktul.
 */
typedef struct {
	char patch_dir[MAX_PATH_LEN];
	char checkpatch_path[MAX_PATH_LEN];
	char maintainer_path[MAX_PATH_LEN];
	char default_text_editor[MAX_PATH_LEN];
	char default_virtual_tester[MAX_PATH_LEN];
} ktul_config;

extern int save_config(const char *filepath, const ktul_config *cfg);
extern int load_config(const char *filepath, ktul_config *cfg);

#endif // CONFIG_H
