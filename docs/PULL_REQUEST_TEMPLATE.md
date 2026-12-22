## Summary

Briefly describe what this PR changes and why.

## Type of change

- [ ] Bug fix (non-breaking change that fixes an issue)
- [ ] New feature (Linux kernel or Debian packaging workflow)
- [ ] Documentation or man page update
- [ ] Build system or packaging improvement
- [ ] Test coverage improvement

## Quality checklist

Build and static analysis:

- [ ] make custom STRICT=1 -- zero warnings
- [ ] make debug && make run -- sanitizers clean
- [ ] make analyze -- no new -fanalyzer findings
- [ ] make check-cert -- no new CERT C violations
- [ ] make audit -- no regressions

Testing:

- [ ] make test -- all tests pass
- [ ] make valgrind -- 0 memory errors
- [ ] Test coverage not reduced (baseline: 75.6% lines / 88.2% functions)
- [ ] New CLI flags or config paths covered by tests under tests/run/

Documentation:

- [ ] man/ktul.1 updated if CLI options changed
- [ ] README.md updated if user-facing behavior changed
- [ ] CHANGELOG.md entry added under [Unreleased]

Code style:

- [ ] make format applied (.clang-format rules)
- [ ] Commit messages include Signed-off-by