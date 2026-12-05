/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/include/debug.h
 * Description: Debugging functions for the program.
 */

#ifdef DEBUG

#include "handle/handle.h"

#define DEBUG_MSG(msg) handle_debug(msg)
#else
#define DEBUG_MSG(msg) ((void)0)
#endif
