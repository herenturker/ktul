# Changelog

All notable changes to ktul are documented here.
Format follows Keep a Changelog 1.1.0.
This project adheres to Semantic Versioning.

## [Unreleased]

## [0.4.0] - 2026-12-27

### Added

- Linux Landlock LSM runtime sandboxing (src/sandbox/sandbox.c, src/sandbox/sandbox.h) isolating child processes prior to execvp() with workload-specific filesystem and network profiles (SANDBOX_PROFILE_PATCH_RO, SANDBOX_PROFILE_DEBIAN_RW, SANDBOX_PROFILE_CVE_NET), gracefully degrading on unsupported kernels
- Parallel execution for checkpatch.pl (-p) across patch series via asynchronous process spawning (spawn_command_async)
- Single-pass batching for get_maintainer.pl (-r) across all non-cover-letter patches instead of repeated per-patch invocations
- FLAG_ALL composite bitmask macro in command.h to strictly reject zero or undefined flag bits ((flags == 0) || (flags & ~FLAG_ALL))
- Integration test tests/run/30-landlock-sandbox.sh verifying Landlock filesystem restriction enforcement (30-test suite)
- Helper utilities path_exists(), can_open_file(), address_exists(), and strip_quotes() for safer filesystem checks and recipient parsing

### Changed

- handle_error() no longer terminates the process (_Noreturn and exit(EXIT_FAILURE) removed); callers now perform explicit resource cleanup before exiting
- Standardized error handling across sandbox.c and command.c using unified goto cleanup exit paths and status return tracking
- Replaced access() TOCTOU-prone file checks with stat() and fopen() validation in import_patch_to_quilt and update_debian_changelog
- Upgraded get_emailing_list() to handle quoted display names, skip parentheses inside display names before locating role tags, and deduplicate addresses across maintainers and CC lists
- Bumped project version macros to 0.4.0 in src/include/ktul.h and aligned CLI help output formatting in src/main.c
- Updated Makefile distclean target to preserve upstream .tar.* source archives while removing generated .deb, .dsc, .changes, and .buildinfo artifacts

### Fixed

- Heap-allocated git_cfg and git_dir path buffers in ktul_apply_sandbox() to stay within -Wframe-larger-than=4096 stack frame limits while ensuring proper free() on all exit paths
- Added missing fseek() error check in apply_dep3_header() and early EOF loop termination in import_patch_to_quilt() and check_debian_cve()
- Fixed fallback_update_changelog() to insert entries only once before the first -- trailer line rather than repeating on subsequent entries
- Removed -flto=auto from LDFLAGS_CUSTOM to avoid linker compatibility issues with custom hardening flags

### Security

- Child processes for patch validation (-p) and recipient discovery (-r) are restricted to read-only access on the kernel tree and /tmp write access, with all network sockets blocked
- Debian packaging subprocesses (quilt, dch) are scoped strictly to ./debian, target patch files, and /tmp
- CVE tracker queries (-S) enforce read-only filesystem access and restrict outbound TCP connections to port 443 (HTTPS) on Landlock ABI v4+ kernels
- Enforced PR_SET_NO_NEW_PRIVS prior to applying Landlock rulesets via landlock_restrict_self()
- Strengthened bitmask validation in create_email_send_command() and get_recipients_command() against invalid or out-of-range flags

[0.4.0]: https://github.com/herenturker/ktul/releases/tag/v0.4.0

## [Unreleased]

## [0.3.0] - 2026-12-22

### Added

- Debian packaging workflow flags:
  - -D/--dep3 <url> -- DEP-3 metadata header injection
  - -b/--bug <no> -- Debian BTS bug reference
  - -q/--quilt-import -- quilt patch import and series update
  - -C/--changelog -- dch-based changelog entry
  - -S/--cve-check <CVE-ID> -- Debian Security Tracker lookup
- Virtual kernel testing via QEMU (-t/--test) with interactive
  configuration prompt
- MIME-encoded author name decoding (=?UTF-8?Q?...?=)
- Reproducible build support (SOURCE_DATE_EPOCH, no __DATE__/__TIME__)
- Dual build profiles: custom (aggressive, arch-specific hardening) and
  debian (dpkg-buildflags, portable, reproducible)
- Full quality pipeline: make coverage, make valgrind, make audit, make ci
- 29-test suite (75.6% line / 88.2% function coverage)
- Documentation: man/ktul.1, CONTRIBUTING.md, SECURITY.md,
  CODE_OF_CONDUCT.md, PULL_REQUEST_TEMPLATE.md

### Changed

- Build system rewritten with profile separation (CFLAGS_custom,
  CFLAGS_debug, CFLAGS_analyze, CFLAGS_debian)
- CHECK_IO, CHECK_SNPRINTF, CHECK_STRFTIME macros for robust I/O
- Defensive parameter validation on all public and internal functions
  (NULL checks, empty-string checks, consistency checks)
- Version string now driven by git describe via -DKTUL_VERSION
- handle_* message functions guard against NULL input

### Fixed

- getopt_long optstring mismatch: -q and -S now match their long_options
  declarations (q no-argument, S required-argument)
- Memory leak in fallback_update_changelog error path
- Buffer overflow in decode_mime_utf8 when dst_size == 0
- NULL pointer dereference in trim, append_unique_lines,
  join_patch_files, copy_config_value, handle_*
- -Wframe-larger-than=4096 failures in import_patch_to_quilt and
  check_debian_cve (moved 4 KB read buffers to heap)
- __DATE__/__TIME__ reproducibility warnings
- rewind replaced with fseek for error reporting

### Security

- Zero confirmed CWE vulnerabilities (Flawfinder audit)
- CERT C clean (make check-cert)
- MISRA C:2023 partial compliance -- 206 documented deviations
  (see docs/deviations.md)
- Reproducible builds verified with make repro
- All 29 tests pass under valgrind -- 0 memory errors, 0 leaks
- No system() or popen() calls; all subprocesses use execvp with argv
- Full hardening on x86-64: RELRO, PIE, CET, stack protector,
  FORTIFY_SOURCE=3, -fstrict-flex-arrays=3

[0.3.0]: https://github.com/herenturker/ktul/releases/tag/v0.3.0