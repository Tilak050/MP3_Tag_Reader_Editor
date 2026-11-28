# Test Report

## Environment

- Compiler: GCC
- Language standard: C11
- Build flags: `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -O2`
- Test runner: Bash
- Fixture: original synthesized `assets/sample.mp3` melody with an ID3v2.4.0 tag

## Automated coverage

The `make test` target runs `tests/run_tests.sh`. It checks:

1. Existing title is displayed.
2. Existing artist is displayed.
3. Existing album is displayed.
4. Existing comment is displayed.
5. Missing year is displayed safely.
6. Missing genre is displayed safely.
7. Title can be edited.
8. Artist can be edited.
9. Album can be edited.
10. A missing year frame can be added.
11. A missing genre frame can be added.
12. Comment can be edited.
13. An invalid edit option is rejected.
14. An invalid MP3/ID3 header is rejected.
15. When FFmpeg is installed, the edited MP3 audio stream is decoded as an additional integrity check.

The script works on a temporary copy and does not modify the committed sample fixture.

## Scope

The test suite was run successfully with all 15 checks passing in the current environment, including the optional FFmpeg decode check. An AddressSanitizer/UndefinedBehaviorSanitizer build also passed the same test suite. The test results apply to the included sample file and the supported ID3v2.4.0 subset documented in the README. They do not establish compatibility with every MP3 file, every ID3 version, or all optional ID3 frame features.
