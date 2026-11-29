/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/main.c
 * Description: Main entry point for the program.
 */

#include "./handle/handle.h"
#include "./input/input.h"
#include "./command/command.h"
#include "./config/config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{

    /*
    if (argc < 2)
    {
        handle_error("Insufficient arguments provided. Please provide at least one argument.");
    }
    */

    KtulConfig config;
    char config_path[MAX_PATH_LEN];

    // (/home/user/.ktulconfig)
    const char *home = getenv("HOME");
    if (home)
    {
        snprintf(config_path, sizeof(config_path), "%s/.ktulconfig", home);
    }
    else
    {
        strcpy(config_path, ".ktulconfig");
    }

    if (load_config(config_path, &config) != 0)
    {
        handle_warning("Config file not found. Using default values.");
        save_config(config_path, &config);
    }

    return 0;
}