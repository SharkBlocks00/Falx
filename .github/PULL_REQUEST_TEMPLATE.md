## What does this change?

<!-- A short description of what this PR does and why. -->

## Related issue

<!-- Link the issue this addresses, if any: Closes #123 -->

## Checklist

- [ ] I built with CMake and `ctest --test-dir build --output-on-failure` passes
- [ ] The build has no new compiler warnings
- [ ] I added or updated tests in `tests/success`, `tests/failure`, or `tests/programs` as appropriate (failure tests use `// Expects: E####`)
- [ ] I did not change an existing `E####` code or a `typeof` string (these are stable)
- [ ] I updated `CHANGELOG.md` under `[Unreleased]`
- [ ] I updated `README.md` / `ROADMAP.md` if this changes documented behavior or completes a planned item