/* SPDX-License-Identifier: MIT */
/*
 * File: src/command/command.h
 * Description: Command handling functions for ktul.
 */

#ifndef COMMAND_H
#define COMMAND_H

#include <stdint.h>

extern const char *command_git;

/* Flags for kernel development */
#define FLAG_ANNOTATE (1U << 0) /* -a / --annotate */
#define FLAG_DRY_RUN (1U << 1) /* -d / --dry-run */
#define FLAG_NO_CC (1U << 2) /* -n / --no-cc */
#define FLAG_CONFIRM (1U << 3) /* -c / --confirm */
#define FLAG_CHECKPATCH (1U << 4) /* -p / --checkpatch */
#define FLAG_GET_RECIPIENTS (1U << 5) /* -r / --get-recipients */
#define FLAG_HELP (1U << 6) /* -h / --help */
#define FLAG_VERSION (1U << 7) /* -v / --version */
#define FLAG_VIRTUAL_TESTING (1U << 8) /* -t / --test */

/* Flags for Debian packaging management */
#define FLAG_DEP3 (1U << 9) /* -D / --dep3 */
#define FLAG_BUG (1U << 10) /* -b / --bug */
#define FLAG_QUILT_IMPORT (1U << 11) /* -q / --quilt-import */
#define FLAG_CHANGELOG (1U << 12) /* -C / --changelog */
#define FLAG_CVE_CHECK (1U << 13) /* -S / --cve-check */

#define FLAG_ALL                                                            \
	(FLAG_ANNOTATE | FLAG_DRY_RUN | FLAG_NO_CC | FLAG_CONFIRM |         \
	 FLAG_CHECKPATCH | FLAG_GET_RECIPIENTS | FLAG_HELP | FLAG_VERSION | \
	 FLAG_VIRTUAL_TESTING | FLAG_DEP3 | FLAG_BUG | FLAG_QUILT_IMPORT |  \
	 FLAG_CHANGELOG | FLAG_CVE_CHECK)

/* Structure to hold command-line options */
typedef struct {
	uint32_t flags;
	const char *dep3_origin; /* -D / --dep3 <commit-url> */
	const char *debian_bug; /* -b / --bug <bug-no> */
	const char *cve_id; /* -S / --cve-check <CVE-ID> */
	const char *config_path; /* -f / --config <file> */
	const char *output_path; /* -o / --output <file> */
} ktul_opts;

/* kernel development commands */
extern char *create_email_send_command(const char *email_list, const char *file,
				       uint32_t flags);

extern char *get_recipients_command(const char *config_path, char **patches,
				    int count, uint32_t flags);

extern char *check_patch_command(const char *config_path, const char *filepath,
				 uint32_t flags);
extern int run_virtual_testing_command(const char *config_path, uint32_t flags);

/* Debian packaging management commands */
extern int run_deb_pkg_management_command(const char *config_path,
					  const ktul_opts *opts,
					  char **patch_files, int patch_count);

extern int apply_dep3_header(const char *patch_path, const char *origin_arg,
			     const char *bug_no);

extern int import_patch_to_quilt(const char *patch_path);

extern int update_debian_changelog(const char *patch_path, const char *bug_no);

extern int check_debian_cve(const char *cve_id);

#endif // COMMAND_H
