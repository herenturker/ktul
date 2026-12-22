# ktul

ktul is a lightweight CLI tool written in C that automates patch
validation, recipient discovery, and git send-email command generation
for Linux kernel development. It also supports Debian kernel packaging
workflows (DEP-3 headers, quilt imports, changelog entries, and CVE
lookups via the Debian Security Tracker).

## Features

- Strict Patch Validation: Runs checkpatch.pl with --strict --codespell
  --subjective across one or more patch files.
- Automated Recipient Discovery: Parses get_maintainer.pl output,
  separates maintainers (--to) from reviewers/lists (--cc), and
  deduplicates addresses across multi-patch series.
- Command Generation: Builds ready-to-run git send-email commands with
  customizable flags (--annotate, --dry-run, --confirm, --no-cc).
- Debian Packaging Workflow: DEP-3 header injection, quilt patch import,
  dch changelog updates, and CVE lookup against the Debian Security
  Tracker.
- Virtual Testing: Launches a QEMU-based kernel test environment with an
  interactive configuration prompt.
- Zero Runtime Dependencies: Standard POSIX/libc only. No shell
  invocation, no system()/popen(); all subprocesses use fork/execvp with
  argument vectors.

## Quality and Testing

ktul is developed with defensive programming and audited against
multiple standards:

| Standard / Tool        | Status                                          |
|------------------------|-------------------------------------------------|
| MISRA C:2023           | Partial compliance (206 documented deviations)  |
| CERT C                 | Clean (make check-cert)                         |
| CWE (Flawfinder)       | 0 vulnerabilities (make check-security)         |
| Line coverage          | 75.6% (909/1203)                                |
| Function coverage      | 88.2% (30/34)                                   |
| Valgrind               | 0 errors, 0 leaks (make valgrind)               |
| Sanitizers             | ASan + UBSan clean (make debug && make run)     |
| Reproducibility        | Verified (make repro)                           |

### Build profiles

| Command          | Purpose                                           |
|------------------|---------------------------------------------------|
| make custom      | Aggressive profile: full hardening, arch-specific |
| make debug       | custom + ASan/UBSan                               |
| make analyze     | GCC -fanalyzer static analysis                    |
| make debian      | dpkg-buildflags, portable, reproducible           |
| make coverage    | Build + run tests + LCOV/HTML report              |
| make valgrind    | Full test suite under valgrind                    |
| make audit       | MISRA + CERT + CWE + hardening check              |
| make check       | cppcheck + clang-tidy (general)                   |
| make ci          | Full pipeline (clean + custom + debian + tests)   |

### Security hardening

The custom profile enables, on x86-64 and aarch64:

- Full RELRO (-Wl,-z,relro,-z,now)
- PIE (Position Independent Executable)
- CET (-fcf-protection=full, -Wl,-z,ibt,-z,shstk)
- Stack protector (-fstack-protector-strong)
- FORTIFY_SOURCE=3, -fstrict-flex-arrays=3
- -ftrivial-auto-var-init=zero (zero-init locals)
- -fzero-call-used-regs=used-gpr (register zeroing on return)
- Reproducible builds -- SOURCE_DATE_EPOCH, no __DATE__/__TIME__

## Build and Install

Local build (recommended for development):

    make custom STRICT=1

Install system-wide (default prefix: /usr/local):

    sudo make install

Or copy the binary manually:

    sudo install -m 0755 build/custom/ktul /usr/local/bin/ktul

For Debian-style packaging (dpkg-buildflags, reproducible):

    make debian

## Configuration

On first run, ktul creates a default ~/.ktulconfig file:

    PATCH_DIR=./patches
    CHECKPATCH_PATH=./scripts/checkpatch.pl
    MAINTAINER_PATH=./scripts/get_maintainer.pl
    DEFAULT_TEXT_EDITOR=nano
    DEFAULT_VIRTUAL_TESTER=qemu-system-x86_64

## Usage

Run ktul from the root of your Linux kernel (or Debian kernel packaging)
repository:

    ktul [OPTIONS] <patch-file>...

### Options

| Flag | Long Option              | Description                                                     |
|------|--------------------------|-----------------------------------------------------------------|
| -a   | --annotate               | Add --annotate flag to git send-email                           |
| -d   | --dry-run                | Add --dry-run flag to git send-email                            |
| -n   | --no-cc                  | Exclude CC recipients (maintainers only)                        |
| -c   | --confirm                | Add --confirm=always to git send-email                          |
| -p   | --checkpatch             | Run checkpatch.pl with strict rules                             |
| -r   | --get-recipients         | Run get_maintainer.pl and generate git send-email command       |
| -D   | --dep3 <commit-url>      | Prepend Debian DEP-3 metadata headers to the patch              |
| -b   | --bug <bug-no>           | Associate a Debian BTS bug number (Bug-Debian: / Closes:)       |
| -q   | --quilt-import           | Import patch into debian/patches/bugfix/all/, update series     |
| -C   | --changelog              | Append patch summary to debian/changelog via dch                |
| -S   | --cve-check <CVE-ID>     | Query Debian Security Tracker for linux status across releases  |
| -t   | --test                   | Run virtual testing (QEMU)                                      |
| -v   | --version                | Display version                                                 |
| -h   | --help                   | Display help                                                    |

Running ktul with a patch file but no flags defaults to -p -r.

### Examples

Validate a patch and generate the git send-email command with --annotate:

    ktul -p -r -a 0001-docs-timers-hpet-Modernize-file-references.patch

Process an entire patch series (deduplicating recipients across all
patches):

    ktul -p -r -d 0000-cover-letter.patch 0001-*.patch 0002-*.patch

Apply DEP-3 headers, import into quilt, and update debian/changelog:

    ktul -D https://kernel.org -b 1089421 -q -C 0001-fix.patch

Query a CVE in Debian's linux source package:

    ktul -S CVE-2024-1086

## Development

See CONTRIBUTING.md for coding style, commit conventions, and test
requirements. See SECURITY.md for vulnerability disclosure.

## License

MIT License -- see LICENSE for details.

### Note

This is a personal project. LLM assistance was used for code review and
documentation.