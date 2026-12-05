# Security Policy

## Supported Versions

Security updates and bug fixes are actively provided for the following versions of `ktul`:

| Version | Supported          |
| ------- | ------------------ |
| 0.2.x   | :white_check_mark: |
| < 0.2.0 | :x:                |

## Reporting a Vulnerability

Because `ktul` handles file operations, process execution (`fork`/`execvp`), and kernel patch workflows, security issues (such as command injection, path traversal, or memory safety bugs) are taken seriously.

**Please do not report security vulnerabilities through public GitHub issues.**

Instead, please report them directly via email to the maintainer:
* **Email:** `habilerenturker@hotmail.com`
* **Subject:** `[SECURITY] ktul vulnerability report (DD-MM-YYYY-NAME)`

**Other kinds of problems can be reported through public GitHub issues.**

### What to Expect
* **Initial Response:** You will receive an acknowledgment within **48 hours**.
* **Assessment & Fix:** Once confirmed, a fix will be developed and tested privately before a public release and advisory are published.
* **Credit:** Reporters will be credited in the release notes and commit history unless anonymity is requested.
