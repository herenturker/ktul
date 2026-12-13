/* SPDX-License-Identifier: MIT */
/*
 * File: src/include/debug.h
 * Description: Debugging functions for ktul.
 */

#ifdef DEBUG

#include "handle/handle.h"

#define DEBUG_MSG(msg) handle_debug(msg)
#else
#define DEBUG_MSG(msg) ((void)0)
#endif
