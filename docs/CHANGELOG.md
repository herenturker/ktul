# Changelog

All notable changes to ktul are documented here.
Format follows Keep a Changelog 1.1.0.
This project adheres to Semantic Versioning.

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