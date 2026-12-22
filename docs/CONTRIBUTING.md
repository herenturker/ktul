# Contributing to ktul

Thank you for your interest in contributing to ktul. Whether you are
reporting a bug, proposing a new Linux kernel or Debian packaging
workflow feature, or submitting a patch, your help is welcome.

## Development Environment and Standards

ktul is written in strict GNU11 (-std=gnu11 -D_GNU_SOURCE) with zero
runtime dependencies beyond standard POSIX/libc.

### Coding style

Follows the Linux Kernel Coding Style (8-column tab indentation, K&R
braces, snake_case naming).

Format your changes with the repository's .clang-format:

    make format

Verify with checkpatch.pl (no new warnings):

    /path/to/linux/scripts/checkpatch.pl --no-tree -f src/...

### Build and quality gates

All contributions must compile with the aggressive profile and zero
warnings, and pass the full quality pipeline:

    make clean
    make custom STRICT=1
    make debug
    make analyze
    make test
    make check-cert
    make audit
    make coverage
    make valgrind

Every PR must:

- Compile cleanly under make custom STRICT=1
- Pass all tests (make test)
- Introduce no new ASan/UBSan/valgrind findings
- Not reduce test coverage (baseline: 75.6% lines / 88.2% functions)
- Not introduce new MISRA/CERT/CWE violations without documented
  deviations

If you add or modify a CLI flag or configuration path, update:

- man/ktul.1
- README.md (options table)
- The test suite under tests/run/

### Adding tests

Tests live in tests/run/*.sh. Each test:

1. Sources tests/lib/common.sh
2. Calls setup_env (creates an isolated TEST_HOME, TEST_WORK, MOCK_BIN)
3. Uses make_mock or make_recording_mock for stubbing external tools
4. Uses assert_contains or assert_exit for verification
5. Ends with echo "  PASS"

See tests/run/06-checkpatch-ok.sh as a reference.

## Commit message guidelines

Follow Linux kernel commit message conventions:

- Concise subsystem prefix in the subject line:
  dep3: add header generation
  quilt: support series import
  build: fix install path
- Subject line under 72 characters, imperative mood
- Explain why the change is needed in the body
- Include a Signed-off-by: Your Name <your.email@example.com> line
  (Developer Certificate of Origin)

## Submitting changes

1. Fork the repository and create a feature branch from main.
2. Run the full quality pipeline (make ci) locally.
3. Commit your changes with clear messages and Signed-off-by tags.
4. Open a Pull Request describing the motivation and test results.