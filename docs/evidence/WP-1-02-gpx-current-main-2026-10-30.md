# WP-1-02 — current-main GPX host test evidence (2026-10-30)

Evidence level: **host package test**. This is **not** a full-checkout or linked SpicaBike/record/storage integration result.

## Provenance

Base GitHub `main` at verification: `db70e721949578cab427795d1fd7cba0b5056c21` (merge of PR #178).

The execution container could not resolve `github.com` for `git clone`. Instead, the following **complete, unmodified individual blobs** were retrieved from the authenticated GitHub repository file API at that precise `main`, reconstructed in a local directory with the same relative paths, and individually checked by `git hash-object` against GitHub's blob SHAs **before** executing the tests:

| File | Verified Git blob SHA-1 |
| --- | --- |
| `apps/bike/gpx/Makefile` | `5068fb15e398c7763e5e8f2d4a3ab5ca117788ad` |
| `apps/bike/gpx/include/spica_gpx.h` | `adbef76ba9c96fe942cbf498cf07e2832a655b73` |
| `apps/bike/gpx/src/spica_gpx.c` | `9e1a5c396893253803ec3bf03db3cf7ab6bacaf7` |
| `apps/bike/gpx/tests/test_gpx.c` | `a6f21aa3a36d955307f8a3dbc2446320fb1cf1cb` |
| `apps/bike/gpx/tests/fixtures/two_points.gpx` | `82528e8600b21e5122eea05f6e8d1b84ceda2058` |
| `apps/bike/services/include/spica_services.h` | `edae69c2d57918a1706f3bfd92b70d4deca56579` |

These are real repository source and test files, not copied/reimplemented policy or mock tests. The package was run with its original Makefile and golden GPX fixture. There was no local change to these six files. There is **no** claim that the rest of the repository was reconstructed or that the overall checkout was clean.

## Actually executed

Host: Linux 6.18.57; GNU Make 4.4.1; GCC 14.2.0; Clang 17.0.0. Commands below are relative to the directory holding the reconstructed repository paths.

| Check | Command / configuration | Outcome |
| --- | --- | --- |
| GPX real package suite, GCC | `make -C apps/bike/gpx test CC=gcc` | **PASS** — `Spica GPX codec host tests: OK` |
| GPX real package suite, Clang | `make -C apps/bike/gpx test CC=clang` | **PASS** — same test output |
| GPX real package suite, Clang ASan | `make -C apps/bike/gpx test CC=clang 'CFLAGS=-std=c99 -Wall -Wextra -Werror -pedantic -O1 -g -fno-omit-frame-pointer -fsanitize=address' 'LDLIBS=-lm -fsanitize=address'` | **PASS** — same test output |
| GPX real package suite, Clang UBSan | `make -C apps/bike/gpx test CC=clang 'CFLAGS=-std=c99 -Wall -Wextra -Werror -pedantic -O1 -g -fno-omit-frame-pointer -fsanitize=undefined' 'LDLIBS=-lm -fsanitize=undefined'` | **PASS** — same test output |
| GPX source static analysis | `clang --analyze -std=c99 -Wall -Wextra -Werror -pedantic -Iapps/bike/gpx/include -Iapps/bike/services/include apps/bike/gpx/src/spica_gpx.c` | **PASS**, no diagnostic output |

All four GPX suite commands compiled and ran `apps/bike/gpx/tests/test_gpx.c` against the actual `spica_gpx.c`, rather than testing an extracted function or a behavior-equivalent stand-in. Exit status was zero for each command.

## Not verified

**NOT RUN**: `make -C apps/bike/storage test`, `make -C apps/bike/record test`, `make -C apps/bike/record integration`, root `make check`, and `make doctor`/ARM cross-build. Those need a full trustworthy source tree, including the storage, ride, record and simulator modules. The private repository is accessible via the connected GitHub file API, but the execution container cannot clone it over the network.

**NOT RUN / MANUAL**: GT-I5700 hardware, actual microSD retention under power loss, installation, flash, boot and recovery. No device command was executed. GitHub Actions intentionally not used because the quota is exhausted.

This evidence is one step toward closing the agent-side verification scope of **WP-1-02**, which remains **PARTIAL** pending linked end-to-end tests. The next agent-actionable scope is to run and fix real source-matched storage + record/SpicaBike integration and repository-wide checks; do not substitute this narrow GPX result for them.
