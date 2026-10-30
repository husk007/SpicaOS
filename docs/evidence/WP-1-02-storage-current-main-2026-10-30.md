# WP-1-02 — verified current-main SRL1 storage host tests (2026-10-30)

**Evidence level: real host storage package test only.** This is not the full SpicaBike/GPX/storage/record integration, a repository-wide `make check`, a cross-build or physical microSD evidence.

## Provenance

GitHub `main` at the time of this verification: `eccd8bde57bec86b179cc3782c91c44e5d9cb6b2` (PR #179 merge). The execution container still could not resolve `github.com` for `git clone`. I retrieved each of the six complete, unmodified storage package files through the authenticated GitHub file API, restored the original relative paths, and verified the Git blob SHA-1 (the Git `blob <length>\0<bytes>` calculation) against the file API SHA. The six checks all passed. No repository code was edited for these tests.

| Verified file | Git blob SHA-1 |
| --- | --- |
| `apps/bike/storage/Makefile` | `cf97e965d084c5ce24f9094f8772c5147fb5af6b` |
| `apps/bike/storage/include/spica_storage.h` | `6314e8ef108a5deca781473c902af48c8d31d6fe` |
| `apps/bike/storage/src/spica_storage.c` | `0ac0b400af19ca049a3bbbf8a55e7a1bb03cb0b2` |
| `apps/bike/storage/tests/test_storage.c` | `7f6e9fc34b566ec8d2ac274fc92be9e6518938c4` |
| `apps/bike/storage/tests/test_open_name_swap.c` | `9cdd55769f7fcca8c6b2f7fcce9cd26f43fde78f` |
| `apps/bike/storage/tests/test_scan_close_fault.c` | `95b9cb5c5978349c07dd8530e60765bed462576d` |

The six files were reconstructed only as a temporary local working set, not as a claimed complete checkout. No proprietary blobs or target-device data were involved.

## Actually executed

Environment: Linux 6.18.57 x86_64; GNU Make 4.4.1; GCC 14.2.0; Clang 17.0.0. Run from the reconstructed source root:

| Control | Exact command | Result |
| --- | --- | --- |
| Storage full package tests (GCC) | `make -C apps/bike/storage test CC=gcc` | **PASS**, exit 0 |
| Storage full package tests (Clang) | `make -C apps/bike/storage test CC=clang` | **PASS**, exit 0 |
| Storage full package tests (Clang AddressSanitizer) | `make -C apps/bike/storage test CC=clang CFLAGS='-std=c99 -Wall -Wextra -Werror -pedantic -O1 -g -fsanitize=address -fno-omit-frame-pointer'` | **PASS**, exit 0 |
| Storage full package tests (Clang UndefinedBehaviorSanitizer) | `make -C apps/bike/storage test CC=clang CFLAGS='-std=c99 -Wall -Wextra -Werror -pedantic -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'` | **PASS**, exit 0 |
| Storage implementation static analysis | `clang --analyze -std=c99 -Wall -Wextra -Werror -pedantic -Iapps/bike/storage/include apps/bike/storage/src/spica_storage.c` | **PASS**, exit 0, no diagnostics |
| Explicit close/fsync fault suite check (GCC) | `gcc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iapps/bike/storage/include apps/bike/storage/src/spica_storage.c apps/bike/storage/tests/test_scan_close_fault.c -Wl,--wrap=close -Wl,--wrap=fsync -o /tmp/spica-storage-scan-close-fault-test && /tmp/spica-storage-scan-close-fault-test` | **PASS**, exit 0 |

The unmodified `Makefile` compiles and **runs all three checked-in executables** on every `make test`: `test_storage.c`, `test_open_name_swap.c` (GNU `--wrap=read`) and `test_scan_close_fault.c` (GNU `--wrap=close`/`--wrap=fsync`). Output under every compiler configuration contained `Spica storage host tests: OK` and `Spica storage journal-name race host tests: OK`; the third executable is silent on success but returns 0. It was also run separately to confirm success.

## Scope and outstanding evidence

This test establishes **host package-level execution of the original storage implementation and its three original suites**, including deterministic simulated failure paths. It does not establish durability under actual sudden power loss.

**NOT RUN**: `make -C apps/bike/record test`, `make -C apps/bike/record integration`, complete-checkout `make check`, `make doctor` or an ARM cross-build. The complete repository was not accessible to the execution container over GitHub DNS, despite API access to individual files. The next agent-actionable work is to run linked recorder/ride/SpicaBike integration from a verified complete source snapshot, diagnose failures, and only then reassess WP-1-02 completion.

**MANUAL / NOT RUN**: physical GT-I5700 behavior, microSD power-loss tests, flashing, installation and recovery. GitHub Actions intentionally not invoked (quota exhausted). **WP-1-02 remains PARTIAL.**
