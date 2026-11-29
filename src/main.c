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

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        handle_error("Insufficient arguments provided. Please provide at least one argument.");
    }

    return 0;
}