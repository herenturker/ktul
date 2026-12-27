/* SPDX-License-Identifier: MIT */
/*
 * File: src/sandbox/sandbox.c
 * Description: Linux Landlock LSM sandboxing implementation for ktul.
 */

#include "sandbox.h"
#include "../handle/handle.h"

#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/landlock.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef __NR_landlock_create_ruleset
#define __NR_landlock_create_ruleset 444
#endif

#ifndef __NR_landlock_add_rule
#define __NR_landlock_add_rule 445
#endif

#ifndef __NR_landlock_restrict_self
#define __NR_landlock_restrict_self 446
#endif

/**
 * @brief Creates a Landlock ruleset using the kernel system call.
 *
 * @details Wrapper around the landlock_create_ruleset system call.
 *          Creates a new ruleset or queries the supported Landlock ABI
 *          version when attr is NULL and flags contains
 *          LANDLOCK_CREATE_RULESET_VERSION.
 *
 * @param attr Pointer to the ruleset attributes, or NULL when querying
 *             the supported ABI version.
 * @param size Size of the ruleset attributes structure.
 * @param flags Flags controlling the ruleset creation operation.
 *
 * @return int File descriptor of the created ruleset on success.
 *             Supported Landlock ABI version when querying the version.
 *             -1 if the system call fails.
 */
static inline int ll_create_ruleset(const struct landlock_ruleset_attr *attr,
				    size_t size, uint32_t flags)
{
	return (int)syscall(__NR_landlock_create_ruleset, attr, size, flags);
}

/**
 * @brief Adds a rule to an existing Landlock ruleset.
 *
 * @details Wrapper around the landlock_add_rule system call.
 *          Associates the specified rule attributes with the ruleset
 *          identified by its file descriptor.
 *
 * @param ruleset_fd File descriptor of the Landlock ruleset.
 * @param type Type of rule to add, specified by enum landlock_rule_type.
 * @param rule_attr Pointer to the attributes describing the rule.
 * @param flags Flags controlling the rule addition operation.
 *
 * @return int 0 on success, -1 if the system call fails.
 */
static inline int ll_add_rule(int ruleset_fd, enum landlock_rule_type type,
			      const void *rule_attr, uint32_t flags)
{
	return (int)syscall(__NR_landlock_add_rule, ruleset_fd, type, rule_attr,
			    flags);
}

/**
 * @brief Applies a Landlock ruleset to the calling process.
 *
 * @details Wrapper around the landlock_restrict_self system call.
 *          Restricts the calling thread according to the permissions
 *          defined in the specified ruleset.
 *
 * @param ruleset_fd File descriptor of the Landlock ruleset to apply.
 * @param flags Flags controlling the restriction operation.
 *
 * @return int 0 on success, -1 if the system call fails.
 *
 * @note The calling process must have the required privileges,
 *       including the appropriate no_new_privs setting.
 */
static inline int ll_restrict_self(int ruleset_fd, uint32_t flags)
{
	return (int)syscall(__NR_landlock_restrict_self, ruleset_fd, flags);
}

/**
 * @brief Adds a filesystem access rule for a specified path.
 *
 * @details Opens the specified path using O_PATH and retrieves its
 *          filesystem metadata using fstat(). If the path refers to
 *          a regular file or another non-directory object, directory-only
 *          access permissions are removed from the requested access mask.
 *
 *          Constructs a LANDLOCK_RULE_PATH_BENEATH rule and adds it to
 *          the specified ruleset. Paths that do not exist or cannot be
 *          resolved because of a missing directory component are ignored.
 *
 * @param ruleset_fd File descriptor of the Landlock ruleset.
 * @param path Filesystem path to which the access rule applies.
 * @param access Bitmask of Landlock filesystem access permissions
 *               to grant.
 *
 * @return int 0 if the rule is successfully added or the path is NULL,
 *             empty, or does not exist.
 *             -1 if opening the path, retrieving its metadata, or adding
 *             the rule fails.
 *
 * @note The function closes the opened path file descriptor before
 *       returning.
 * @note Directory-only permissions are excluded for non-directory paths.
 */
static int add_path_rule(int ruleset_fd, const char *path, uint64_t access)
{
	if ((path == NULL) || (path[0] == '\0')) {
		return 0;
	}

	int fd = open(path, O_PATH | O_CLOEXEC);
	if (fd < 0) {
		if (errno == ENOENT || errno == ENOTDIR) {
			return 0;
		}
		return -1;
	}

	struct stat st;
	if (fstat(fd, &st) < 0) {
		close(fd);
		return -1;
	}

	uint64_t effective_access = access;
	if (!S_ISDIR(st.st_mode)) {
		uint64_t file_only_mask = LANDLOCK_ACCESS_FS_EXECUTE |
					  LANDLOCK_ACCESS_FS_WRITE_FILE |
					  LANDLOCK_ACCESS_FS_READ_FILE;
#ifdef LANDLOCK_ACCESS_FS_TRUNCATE
		file_only_mask |= LANDLOCK_ACCESS_FS_TRUNCATE;
#endif
		effective_access &= file_only_mask;
	}

	struct landlock_path_beneath_attr attr = {
		.allowed_access = effective_access,
		.parent_fd = fd,
	};

	int ret = ll_add_rule(ruleset_fd, LANDLOCK_RULE_PATH_BENEATH, &attr, 0);
	close(fd);
	return ret;
}

/**
 * @brief Adds filesystem access rules for a NULL-terminated path list.
 *
 * @details Iterates through the provided array of filesystem paths and
 *          calls add_path_rule() for each entry using the same access
 *          permission mask.
 *
 *          Stops processing and returns immediately if adding any
 *          individual path rule fails.
 *
 * @param ruleset_fd File descriptor of the Landlock ruleset.
 * @param paths NULL-terminated array of filesystem paths.
 * @param access Bitmask of Landlock filesystem access permissions
 *               to grant to each path.
 *
 * @return int 0 if all applicable path rules are successfully added
 *             or paths is NULL.
 *             -1 if adding any individual path rule fails.
 *
 * @note Missing paths are ignored by add_path_rule() and do not cause
 *       this function to fail.
 */
static int add_path_list(int ruleset_fd, const char *const *paths,
			 uint64_t access)
{
	if (paths == NULL) {
		return 0;
	}

	for (size_t i = 0; paths[i] != NULL; i++) {
		if (add_path_rule(ruleset_fd, paths[i], access) < 0) {
			return -1;
		}
	}
	return 0;
}

/**
 * @brief Applies a Landlock filesystem and network sandbox.
 *
 * @details Creates and configures a Landlock ruleset according to the
 *          selected sandbox profile, adds the required filesystem and
 *          network access rules, and applies the restrictions to the
 *          calling thread.
 *
 *          The ruleset grants read-only access to common system
 *          directories and read/write access to selected paths depending
 *          on the active profile.
 *
 *          Supported profiles:
 *
 *          - SANDBOX_PROFILE_NONE:
 *            Disables sandboxing without applying any restrictions.
 *
 *          - SANDBOX_PROFILE_PATCH_RO:
 *            Grants read-only access to the current directory, read/write
 *            access to /tmp, and read-only access to selected Git
 *            configuration paths under HOME.
 *
 *          - SANDBOX_PROFILE_DEBIAN_RW:
 *            Grants read/write access to ./debian and /tmp.
 *            Enables the REFER filesystem permission when supported
 *            by the detected Landlock ABI.
 *
 *          - SANDBOX_PROFILE_CVE_NET:
 *            Grants read-only access to /tmp and, when supported by
 *            Landlock ABI version 4 or later, allows outgoing TCP
 *            connections to port 443.
 *
 *          All active profiles additionally configure read-only access
 *          to common system directories and read/write access to selected
 *          device files. Additional read-only and read/write paths can
 *          be supplied through extra_ro_paths and extra_rw_paths.
 *
 *          The function enables PR_SET_NO_NEW_PRIVS before applying
 *          the ruleset using landlock_restrict_self().
 *
 * @param profile Sandbox profile specifying the filesystem and network
 *                access restrictions to apply.
 * @param extra_rw_paths NULL-terminated array of additional filesystem
 *                       paths to which read/write access is granted.
 *                       May be NULL.
 * @param extra_ro_paths NULL-terminated array of additional filesystem
 *                       paths to which read-only access is granted.
 *                       May be NULL.
 *
 * @return int 0 if sandboxing is successfully applied, the selected
 *             profile is SANDBOX_PROFILE_NONE, or Landlock is unavailable
 *             or unsupported by the kernel.
 *             -1 if ruleset creation, rule addition, privilege
 *             configuration, or restriction application fails.
 *
 * @note Landlock filesystem permissions depend on the ABI version
 *       supported by the running kernel.
 * @note Network restrictions are configured only when the required
 *       Landlock network permissions are available and ABI version 4
 *       or later is supported.
 * @note Missing paths in the predefined or additional path lists
 *       are ignored.
 * @note PR_SET_NO_NEW_PRIVS affects the calling thread and cannot
 *       be reverted.
 * @note Successfully applied Landlock restrictions cannot be removed
 *       from the calling thread.
 * @warning This function changes the security restrictions of the
 *          calling thread. It should be called before executing
 *          untrusted code.
 */
int ktul_apply_sandbox(enum ktul_sandbox_profile profile,
		       const char *const *extra_rw_paths,
		       const char *const *extra_ro_paths)
{
	int status = -1;
	int ruleset_fd = -1;
	char *git_cfg = NULL;
	char *git_dir = NULL;

	if (profile == SANDBOX_PROFILE_NONE) {
		return 0;
	}

	int abi = ll_create_ruleset(NULL, 0, LANDLOCK_CREATE_RULESET_VERSION);
	if (abi < 0) {
		if ((errno == ENOSYS) || (errno == EOPNOTSUPP)) {
			status = 0;
		}
		goto cleanup;
	}

	struct landlock_ruleset_attr attr = { 0 };

	attr.handled_access_fs =
		LANDLOCK_ACCESS_FS_EXECUTE | LANDLOCK_ACCESS_FS_WRITE_FILE |
		LANDLOCK_ACCESS_FS_READ_FILE | LANDLOCK_ACCESS_FS_READ_DIR |
		LANDLOCK_ACCESS_FS_REMOVE_DIR | LANDLOCK_ACCESS_FS_REMOVE_FILE |
		LANDLOCK_ACCESS_FS_MAKE_CHAR | LANDLOCK_ACCESS_FS_MAKE_DIR |
		LANDLOCK_ACCESS_FS_MAKE_REG | LANDLOCK_ACCESS_FS_MAKE_SOCK |
		LANDLOCK_ACCESS_FS_MAKE_FIFO | LANDLOCK_ACCESS_FS_MAKE_BLOCK |
		LANDLOCK_ACCESS_FS_MAKE_SYM;

#ifdef LANDLOCK_ACCESS_FS_REFER
	if (abi >= 2 && profile == SANDBOX_PROFILE_DEBIAN_RW) {
		attr.handled_access_fs |= LANDLOCK_ACCESS_FS_REFER;
	}
#endif

#ifdef LANDLOCK_ACCESS_FS_TRUNCATE
	if (abi >= 3) {
		attr.handled_access_fs |= LANDLOCK_ACCESS_FS_TRUNCATE;
	}
#endif

#ifdef LANDLOCK_ACCESS_NET_CONNECT_TCP
	if (abi >= 4) {
		attr.handled_access_net = LANDLOCK_ACCESS_NET_BIND_TCP |
					  LANDLOCK_ACCESS_NET_CONNECT_TCP;
	}
#endif

	ruleset_fd = ll_create_ruleset(&attr, sizeof(attr), 0);
	if (ruleset_fd < 0) {
		goto cleanup;
	}

	uint64_t ro_access =
		(LANDLOCK_ACCESS_FS_READ_FILE | LANDLOCK_ACCESS_FS_READ_DIR |
		 LANDLOCK_ACCESS_FS_EXECUTE) &
		attr.handled_access_fs;

	uint64_t rw_access = attr.handled_access_fs;

	static const char *const sys_ro[] = { "/usr",	"/bin", "/sbin", "/lib",
					      "/lib64", "/etc", NULL };

	if (add_path_list(ruleset_fd, sys_ro, ro_access) < 0) {
		goto cleanup;
	}

	uint64_t dev_rw =
		(LANDLOCK_ACCESS_FS_READ_FILE | LANDLOCK_ACCESS_FS_WRITE_FILE) &
		attr.handled_access_fs;
	if (add_path_rule(ruleset_fd, "/dev/null", dev_rw) < 0 ||
	    add_path_rule(ruleset_fd, "/dev/zero", dev_rw) < 0 ||
	    add_path_rule(ruleset_fd, "/dev/urandom", dev_rw) < 0) {
		goto cleanup;
	}

	if (profile == SANDBOX_PROFILE_PATCH_RO) {
		if (add_path_rule(ruleset_fd, ".", ro_access) < 0 ||
		    add_path_rule(ruleset_fd, "/tmp", rw_access) < 0) {
			goto cleanup;
		}

		const char *home = getenv("HOME");
		if (home != NULL && home[0] != '\0') {
			const size_t path_max = 4096;

			git_cfg = malloc(path_max);
			if (git_cfg == NULL) {
				handle_error(
					"Failed to allocate memory for git_cfg.");
				goto cleanup;
			}

			git_dir = malloc(path_max);
			if (git_dir == NULL) {
				handle_error(
					"Failed to allocate memory for git_dir.");
				goto cleanup;
			}

			int n1 = snprintf(git_cfg, path_max, "%s/.gitconfig",
					  home);
			int n2 = snprintf(git_dir, path_max, "%s/.config/git",
					  home);

			if (n1 > 0 && (size_t)n1 < path_max) {
				if (add_path_rule(ruleset_fd, git_cfg,
						  ro_access) < 0) {
					goto cleanup;
				}
			}
			if (n2 > 0 && (size_t)n2 < path_max) {
				if (add_path_rule(ruleset_fd, git_dir,
						  ro_access) < 0) {
					goto cleanup;
				}
			}
		}
	} else if (profile == SANDBOX_PROFILE_DEBIAN_RW) {
		if (add_path_rule(ruleset_fd, "./debian", rw_access) < 0 ||
		    add_path_rule(ruleset_fd, "/tmp", rw_access) < 0) {
			goto cleanup;
		}
	} else if (profile == SANDBOX_PROFILE_CVE_NET) {
		if (add_path_rule(ruleset_fd, "/tmp", ro_access) < 0) {
			goto cleanup;
		}
#ifdef LANDLOCK_ACCESS_NET_CONNECT_TCP
		if (abi >= 4) {
			struct landlock_net_port_attr net_attr = {
				.allowed_access =
					LANDLOCK_ACCESS_NET_CONNECT_TCP,
				.port = 443,
			};
			if (ll_add_rule(ruleset_fd, LANDLOCK_RULE_NET_PORT,
					&net_attr, 0) < 0) {
				goto cleanup;
			}
		}
#endif
	}

	if (add_path_list(ruleset_fd, extra_ro_paths, ro_access) < 0 ||
	    add_path_list(ruleset_fd, extra_rw_paths, rw_access) < 0) {
		goto cleanup;
	}

	if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) < 0) {
		goto cleanup;
	}

	if (ll_restrict_self(ruleset_fd, 0) < 0) {
		goto cleanup;
	}

	status = 0;

cleanup:
	if (git_cfg != NULL) {
		free(git_cfg);
	}
	if (git_dir != NULL) {
		free(git_dir);
	}
	if (ruleset_fd >= 0) {
		if (close(ruleset_fd) < 0) {
			handle_error("Failed to close ruleset_fd.");
			status = -1;
		}
	}

	return status;
}
