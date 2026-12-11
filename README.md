# ktul

`ktul` is a fast, lightweight CLI tool written in C to automate patch validation, recipient discovery, and `git send-email` command generation for Linux kernel development.

## Features
- **Strict Patch Validation**: Runs `checkpatch.pl` with strict rules (`--strict --codespell --subjective`) across single or multiple patch files.
- **Automated Recipient Discovery**: Parses `get_maintainer.pl` output, separates maintainers (`--to`) from reviewers/lists (`--cc`), and deduplicates addresses across multi-patch series.
- **Command Generation**: Builds ready-to-run `git send-email` commands with customizable flags (`--annotate`, `--dry-run`, `--confirm`, `--no-cc`).
- **Zero-Dependency C**: Uses POSIX process control (`fork`/`execvp`/`pipe`) with no shell-injection overhead and clean memory management.

## Build & Install

```sh
make
```

To make `ktul` available system-wide (recommended so you can run it directly inside your kernel tree):

```sh
sudo ln -sf /$(pwd)/build/ktul /usr/local/bin/ktul
```

## Configuration

On first run, `ktul` creates a default `~/.ktulconfig` file:

```ini
PATCH_DIR=./patches
CHECKPATCH_PATH=./scripts/checkpatch.pl
MAINTAINER_PATH=./scripts/get_maintainer.pl
DEFAULT_TEXT_EDITOR=nano
DEFAULT_VIRTUAL_TESTER=qemu-system-x86_64
```

## Usage

Run `ktul` from the root of your Linux kernel repository:

```sh
ktul [OPTIONS] <patch-file>...
```

### Options

| Flag | Long Option | Description |
| :--- | :--- | :--- |
| `-a` | `--annotate` | Add `--annotate` flag to `git send-email` |
| `-d` | `--dry-run` | Add `--dry-run` flag to `git send-email` |
| `-n` | `--no-cc` | Exclude CC recipients (send to maintainers only) |
| `-c` | `--confirm` | Add `--confirm=always` to `git send-email` |
| `-p` | `--checkpatch` | Run `checkpatch.pl` with strict rules |
| `-r` | `--get-recipients` | Run `get_maintainer.pl` and generate `git send-email` command |
| `-D` | `--dep3 <commit-url>` | Prepend standard Debian DEP-3 metadata headers to the patch file |
| `-b` | `--bug <bug-no>` | Associate a Debian BTS bug number (`Bug-Debian:` / `Closes:`) |
| `-q` | `--quilt-import` | Import patch into `debian/patches/bugfix/all/`, update `series`, and run `quilt push` |
| `-C` | `--changelog` | Append patch summary (and bug reference) to `debian/changelog` via `dch` |
| `-S` | `--cve-check <CVE-ID>` | Query Debian Security Tracker for `linux` source package status across releases |
| `-Q` | `--quiet` | Suppress informational messages and display only errors or requested output |
| `-f` | `--config <file>` | Specify a custom configuration file path |
| `-o` | `--output <file>` | Write generated command output to the specified file |
| `-V` | `--verbose` | Enable verbose output for debugging |
| `-v` | `--version` | Display the version of ktul |
| `-t` | `--test` | Run virtual testing |
| `-h` | `--help` | Display help message and exit |

*(Note: Running `ktul <patch-file>` without flags defaults to `-p -r`.)*

### Examples

Validate a patch and generate the `git send-email` command with `--annotate`:

```sh
ktul -p -r -a 0001-docs-timers-hpet-Modernize-file-references.patch
```

Process an entire patch series (deduplicating recipients across all patches):

```sh
ktul -p -r -d 0000-cover-letter.patch 0001-*.patch 0002-*.patch
```

## License

MIT License — see [LICENSE](LICENSE) for details.

### Note

This is a personal project. LLM assistance was used for the development of `ktul`.
