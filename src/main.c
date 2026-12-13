// SPDX-License-Identifier: MIT
/*
 * File: src/main.c
 * Description: Main entry point for ktul.
 */

#include "./handle/handle.h"
#include "./input/input.h"
#include "./command/command.h"
#include "./config/config.h"
#include "./include/ktul.h"
#include "./include/utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <getopt.h>
#include <unistd.h>

static void print_usage(void)
{
	printf("Usage: ktul [OPTIONS] <patch-file>...\n\n"
	       "Options:\n"
	       "  -a, --annotate          Add --annotate flag to git send-email\n"
	       "  -d, --dry-run           Add --dry-run flag to git send-email\n"
	       "  -n, --no-cc             Exclude CC recipients (maintainers only)\n"
	       "  -c, --confirm           Add --confirm=always to git send-email\n"
	       "  -p, --checkpatch        Run checkpatch.pl with strict rules\n"
	       "  -r, --get-recipients    Run get_maintainer.pl to fetch recipients\n"
	       "  -v, --version           Display the version of ktul\n"
	       "  -t, --test              Run virtual testing\n"
	       "  -h, --help              Display this help message and exit\n"
	       "  -D, --dep3 <commit-url> Add --dep3 flag\n"
	       "  -b, --bug <bug-no>      Add --bug flag\n"
	       "  -q, --quilt-import      Add --quilt-import flag\n"
	       "  -C, --changelog         Add --changelog flag\n"
	       "  -S, --cve-check <CVE-ID> Add --cve-check flag\n"
	       "  -Q, --quiet             Add --quiet flag\n"
	       "  -f, --config <file>     Specify a custom config file path\n"
	       "  -o, --output <file>     Specify an output file for the command\n"
	       "  -V, --verbose           Enable verbose output for debugging\n"
	       "\n");
}

int main(int argc, char *argv[])
{
	uint32_t flags = 0;
	ktul_opts opts = { 0 };
	int opt;

	static struct option long_options[] = {
		/* Flags for kernel development */
		{ "annotate", no_argument, 0, 'a' },
		{ "dry-run", no_argument, 0, 'd' },
		{ "no-cc", no_argument, 0, 'n' },
		{ "confirm", no_argument, 0, 'c' },
		{ "checkpatch", no_argument, 0, 'p' },
		{ "get-recipients", no_argument, 0, 'r' },
		{ "test", no_argument, 0, 't' },

		/* Flags for Debian packaging management */
		{ "dep3", required_argument, 0, 'D' },
		{ "bug", required_argument, 0, 'b' },
		{ "quilt-import", no_argument, 0, 'q' },
		{ "changelog", no_argument, 0, 'C' },
		{ "cve-check", required_argument, 0, 'S' },
		{ "quiet", no_argument, 0, 'Q' },

		/* Flags for general management */
		{ "help", no_argument, 0, 'h' },
		{ "version", no_argument, 0, 'v' },
		{ "config", required_argument, 0, 'f' },
		{ "output", required_argument, 0, 'o' },
		{ "verbose", no_argument, 0, 'V' },
		{ 0, 0, 0, 0 }
	};

	// Parse command-line options
	while ((opt = getopt_long(argc, argv, "adncprhvtCD:b:q:S:Qf:o:V",
				  long_options, NULL)) != -1) {
		switch (opt) {
		case 'a':
			flags |= FLAG_ANNOTATE;
			break;
		case 'd':
			flags |= FLAG_DRY_RUN;
			break;
		case 'n':
			flags |= FLAG_NO_CC;
			break;
		case 'c':
			flags |= FLAG_CONFIRM;
			break;
		case 'p':
			flags |= FLAG_CHECKPATCH;
			break;
		case 'r':
			flags |= FLAG_GET_RECIPIENTS;
			break;
		case 'h':
			print_usage();
			return EXIT_SUCCESS;
		case 'v':
			print_version();
			return EXIT_SUCCESS;
		case 't':
			flags |= FLAG_VIRTUAL_TESTING;
			break;
		case 'D':
			flags |= FLAG_DEP3;
			opts.dep3_origin = optarg;
			break;
		case 'b':
			flags |= FLAG_BUG;
			opts.debian_bug = optarg;
			break;
		case 'q':
			flags |= FLAG_QUILT_IMPORT;
			break;
		case 'C':
			flags |= FLAG_CHANGELOG;
			break;
		case 'S':
			flags |= FLAG_CVE_CHECK;
			opts.cve_id = optarg;
			break;
		case 'f':
			flags |= FLAG_CONFIG;
			opts.config_path = optarg;
			break;
		case 'o':
			flags |= FLAG_OUTPUT;
			opts.output_path = optarg;
			break;
		case 'V':
			flags |= FLAG_VERBOSE;
			break;
		default:
			handle_error(
				"Invalid option. Use -h or --help for usage information.");
		}
	}

	// Check if at least one patch file is provided
	if (optind >= argc && !(flags & FLAG_HELP) && !(flags & FLAG_VERSION) &&
	    !(flags & FLAG_VIRTUAL_TESTING) && !(flags & FLAG_CVE_CHECK)) {
		handle_error(
			"Patch file missing. Use -h or --help for usage information.");
	}

	// Remaining arguments are patch files
	int patch_count = argc - optind;
	char **patch_files = &argv[optind];

	ktul_config config;
	char config_path[MAX_PATH_LEN];

	const char *home = getenv("HOME");

	// Load configuration from the specified config file or default location
	if (home) {
		static const char config_suffix[] = "/.ktulconfig";
		size_t home_len = strlen(home);

		if (home_len > sizeof(config_path) - sizeof(config_suffix)) {
			handle_error(
				"HOME path is too long for the config path.");
		}
		memcpy(config_path, home, home_len);
		memcpy(config_path + home_len, config_suffix,
		       sizeof(config_suffix));
	} else {
		memcpy(config_path, ".ktulconfig", sizeof(".ktulconfig"));
	}

	if (load_config(config_path, &config) != 0) {
		handle_warning("Config file not found. Using default values.");
		save_config(config_path, &config);
	}

	if (flags == 0) {
		handle_warning(
			"No flags specified. Defaulting to --checkpatch and --get-recipients.");
		flags = FLAG_CHECKPATCH | FLAG_GET_RECIPIENTS;
	}

	// Handle the specified flags and execute corresponding commands

	if (flags & FLAG_CHECKPATCH) {
		for (int i = 0; i < patch_count; i++) {
			char *check_cmd = check_patch_command(
				config_path, patch_files[i], flags);
			if (check_cmd != NULL) {
				handle_info(patch_files[i]);
				int ret = run_command_with_pid(check_cmd, NULL);

				free(check_cmd);
				if (ret != 0) {
					handle_error(
						"checkpatch reported errors or warnings.");
				}
			}
		}
		handle_success("All patches passed checkpatch.");
	}

	if (flags & FLAG_GET_RECIPIENTS) {
		char *merged_recipients = NULL;
		size_t merged_len = 0;
		size_t merged_cap = 0;

		for (int i = 0; i < patch_count; i++) {
			char *recipients_cmd = get_recipients_command(
				config_path, patch_files[i], flags);
			if (recipients_cmd != NULL) {
				char *recipients_output = NULL;
				int ret = run_command_with_pid(
					recipients_cmd, &recipients_output);
				free(recipients_cmd);

				if (ret != 0 || recipients_output == NULL) {
					free(recipients_output);
					free(merged_recipients);
					handle_error(
						"Failed to fetch recipients.");
				}

				append_unique_lines(&merged_recipients,
						    &merged_len, &merged_cap,
						    recipients_output);
				free(recipients_output);
			}
		}

		if (merged_recipients != NULL) {
			char ***emailing_list =
				get_emailing_list(merged_recipients);
			free(merged_recipients);

			char *email_list_str =
				create_email_list(emailing_list, flags);
			free_emailing_list(emailing_list);

			char *all_patches_str =
				join_patch_files(patch_files, patch_count);
			char *email_command = create_email_send_command(
				email_list_str, all_patches_str, flags);

			free(email_list_str);
			free(all_patches_str);

			if (email_command != NULL) {
				handle_success(
					"Generated git send-email command:");
				printf("\n%s\n", email_command);
				free(email_command);
			}
		}
	}

	if (flags & FLAG_VIRTUAL_TESTING) {
		run_virtual_testing_command(config_path, flags);
	}

	// Handle Debian packaging management flags
	if (flags & FLAG_DEP3 || flags & FLAG_BUG ||
	    flags & FLAG_QUILT_IMPORT || flags & FLAG_CHANGELOG ||
	    flags & FLAG_CVE_CHECK) {
		opts.flags = flags;
		run_deb_pkg_management_command(config_path, &opts, patch_files,
					       patch_count);
	}

	// Handle general management flags
	if (flags & FLAG_CONFIG || flags & FLAG_OUTPUT ||
	    flags & FLAG_VERBOSE) {
		handle_warning(
			"General management flags are not yet implemented.");
	}

	return EXIT_SUCCESS;
}
