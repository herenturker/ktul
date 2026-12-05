# Contributing to `ktul`

Thank you for your interest in contributing to `ktul`! Whether you are reporting a bug, proposing a new Debian/Linux kernel workflow feature, or submitting a patch, your help is welcome.

## Development Environment & Standards

`ktul` is written in strict **C11** (`-std=c11 -D_GNU_SOURCE`) with zero external runtime dependencies beyond standard POSIX/libc.

### Coding Style
* This project follows the **Linux Kernel Coding Style** (8-column tab indentation, K&R braces, `snake_case` naming).
* Before submitting changes, format your code using the repository's `.clang-format` configuration:
  ```bash
  clang-format -i \$(find src -type f  -name '*.c' -o -name '*.h' )
  ```
* Verify that your code passes `checkpatch.pl` without new warnings:
  ```bash
  /path/to/linux/scripts/checkpatch.pl --no-tree -f src/...
  ```

### Build & Static Analysis Requirements
All contributions must compile cleanly with strict warnings and hardening flags enabled:
```bash
make clean
make STRICT=1
make debug
make analyze
```
* Ensure there are zero memory leaks or undefined behaviors under AddressSanitizer (`make debug`).
* If you add or modify CLI flags or configuration paths, update `man/ktul.1` and `README.md` accordingly.

## Commit Message Guidelines

Follow standard Linux kernel commit message conventions:
* Use a concise subsystem prefix in the subject line (e.g., `dep3: add header generation`, `quilt: support series import`, `build: fix install path`).
* Keep the subject line under 72 characters in the imperative mood.
* Explain *why* the change is needed in the commit body.
* Include a `Signed-off-by: Your Name <your.email@example.com>` line (Developer Certificate of Origin).

## Submitting Changes

1. Fork the repository and create a feature branch from `main`.
2. Commit your changes with clear messages and `Signed-off-by` tags.
3. Open a Pull Request describing the motivation and test results.
