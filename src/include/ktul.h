/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/include/ktul.h
 * Description: Information on ktul.
 */

#ifndef KTUL_H
#define KTUL_H

#include <stdio.h>

#define KTUL_NAME "ktul"
#define KTUL_DESCRIPTION "A lightweight CLI tool to automate patch validation,\nrecipient discovery and command generation\nfor Linux kernel development."
#define KTUL_VERSION_MAJOR 0
#define KTUL_VERSION_MINOR 2
#define KTUL_VERSION_PATCH 1
#define KTUL_VERSION_FULL_NAME "0.2.1-stable"

#define KTUL_ORIGINAL_AUTHOR "Habil Eren Türker"
#define KTUL_YEAR 2026
#define KTUL_LICENSE "MIT License"
#define KTUL_REPO_URL "https://github.com/herenturker/ktul"
#define KTUL_BUG_REPORT "https://github.com/herenturker/ktul/issues"

#define KTUL_BUILD_DATE __DATE__ " " __TIME__

#if defined(__clang__)
#define KTUL_COMPILER "Clang " __clang_version__
#elif defined(__GNUC__)
#define KTUL_COMPILER "GCC " __VERSION__
#else
#define KTUL_COMPILER "Unknown Compiler"
#endif

#if defined(__linux__)
#define KTUL_OS "Linux"
#elif defined(__APPLE__) && defined(__MACH__)
#define KTUL_OS "macOS"
#elif defined(__FreeBSD__)
#define KTUL_OS "FreeBSD"
#elif defined(__unix__)
#define KTUL_OS "Unix"
#else
#define KTUL_OS "Unknown OS"
#endif

#if defined(__x86_64__) || defined(_M_X64)
#define KTUL_ARCH "x86_64"
#elif defined(__aarch64__) || defined(_M_ARM64)
#define KTUL_ARCH "arm64"
#elif defined(__i386__) || defined(_M_IX86)
#define KTUL_ARCH "x86"
#elif defined(__riscv)
#define KTUL_ARCH "RISC-V"
#else
#define KTUL_ARCH "Unknown Arch"
#endif

#define KTUL_PLATFORM KTUL_OS "/" KTUL_ARCH

#define KTUL_VERSION_BANNER                                                               \
    KTUL_NAME " " KTUL_VERSION_FULL_NAME " (" KTUL_PLATFORM ")\n" KTUL_DESCRIPTION "\n\n" \
              "Built:      " KTUL_BUILD_DATE " with " KTUL_COMPILER "\n"                  \
              "Copyright:  (c) 2026 " KTUL_ORIGINAL_AUTHOR "\n"                           \
              "License:    " KTUL_LICENSE "\n"                                            \
              "Repository: " KTUL_REPO_URL "\n"                                           \
              "Bugs:       " KTUL_BUG_REPORT "\n"

static inline void print_version(void)
{
    printf("%s", KTUL_VERSION_BANNER);
}

#endif // KTUL_H