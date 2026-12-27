/* SPDX-License-Identifier: MIT */
/*
 * File: src/sandbox/sandbox.h
 * Description: Linux Landlock LSM sandboxing interface for ktul.
 */

#ifndef KTUL_SANDBOX_H
#define KTUL_SANDBOX_H

enum ktul_sandbox_profile {
	SANDBOX_PROFILE_NONE = 0, /* -t (QEMU): no restrictions */
	SANDBOX_PROFILE_PATCH_RO = 1, /* -p, -r: read-only repo & scripts */
	SANDBOX_PROFILE_DEBIAN_RW = 2, /* -D, -q, -C: write debian/ & patches */
	SANDBOX_PROFILE_CVE_NET = 3 /* -S: HTTPS (443) + read-only /etc */
};

/**
 * @brief Apply Landlock filesystem and network restrictions to the current process.
 *
 * Degrades gracefully (returns 0) if the running kernel does not support Landlock
 * or if Landlock is disabled at boot.
 *
 * @param profile Sandbox access profile for the workload.
 * @param extra_rw_paths NULL-terminated array of additional read-write paths (optional).
 * @param extra_ro_paths NULL-terminated array of additional read-only paths (optional).
 * @return int 0 on success (or unsupported kernel), -1 on failure.
 */
extern int ktul_apply_sandbox(enum ktul_sandbox_profile profile,
			      const char *const *extra_rw_paths,
			      const char *const *extra_ro_paths);

#endif /* KTUL_SANDBOX_H */
