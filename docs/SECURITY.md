# Security Policy

## Supported versions

Security updates and bug fixes are actively provided for the following
versions of ktul:

| Version | Supported          |
|---------|--------------------|
| 0.3.x   | yes                |
| 0.2.x   | yes                |
| < 0.2.0 | no                 |

## Reporting a vulnerability

Because ktul handles file operations, process execution
(fork/execvp), and kernel patch workflows, security issues such as
command injection, path traversal, or memory safety bugs are taken
seriously.

Please do not report security vulnerabilities through public GitHub
issues.

Report them directly via email:

- Email: herenturker@hotmail.com
- Subject: [SECURITY] ktul vulnerability report (DD-MM-YYYY-NAME)

Other kinds of problems can be reported through public GitHub issues.

### What to expect

- Initial Response: acknowledgment within 48 hours.
- Assessment and Fix: once confirmed, a fix is developed and tested
  privately before a public release and advisory are published.
- Credit: reporters are credited in release notes and commit history
  unless anonymity is requested.

## Hardening summary

For reference, ktul is built with:

- Full RELRO, PIE, CET (IBT/SHSTK on x86_64), stack protector
- FORTIFY_SOURCE=3, -fstrict-flex-arrays=3, -ftrivial-auto-var-init=zero
- Reproducible builds (SOURCE_DATE_EPOCH)
- Zero shell invocation -- all subprocesses use execvp with argv
- No system() or popen() usage

See Makefile (HARDENING_CUSTOM) for the complete flag list.