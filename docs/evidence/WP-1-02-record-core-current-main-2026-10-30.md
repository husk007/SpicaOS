# WP-1-02 — Verified original linked recorder/GPX/storage host core (2026-10-30)

## Scope and provenance

The baseline was the GitHub `main` commit `34353c80e1c5f5f66f0ddd23a69a0a27df609835` (after PR #180). The execution host could not clone the private repository because DNS/HTTPS access to `github.com` was unavailable. The eight **unchanged original repository files** below were fetched individually through the connected GitHub file API, restored under their exact relative paths, and checked against the GitHub blob SHA-1 using `git hash-object`.

| Git blob SHA-1 | Original path |
| --- | --- |
| `dbb5b5cdfc1f23f1ecd4056f6084f5f825da7a68` | `apps/bike/record/src/spica_record.c` |
| `706ef1082b7ed84b24636ebe1086e8be664ea767` | `apps/bike/record/include/spica_record.h` |
| `4083a4889cb77d26fc3f221389b8d5943b87e370` | `apps/bike/record/tests/test_record.c` |
| `9e1a5c396893253803ec3bf03db3cf7ab6bacaf7` | `apps/bike/gpx/src/spica_gpx.c` |
| `adbef76ba9c96fe942cbf498cf07e2832a655b73` | `apps/bike/gpx/include/spica_gpx.h` |
| `0ac0b400af19ca049a3bbbf8a55e7a1bb03cb0b2` | `apps/bike/storage/src/spica_storage.c` |
| `6314e8ef108a5deca781473c902af48c8d31d6fe` | `apps/bike/storage/include/spica_storage.h` |
| `edae69c2d57918a1706f3bfd92b70d4deca56579` | `apps/bike/services/include/spica_services.h` |

All eight SHA checks: **PASS**. Unlike an isolated contract model, the original checked-in `test_record.c` was compiled and run against the **actual original** `spica_record.c`, `spica_gpx.c` and `spica_storage.c` implementations. No project-internal API was mocked. The suite has 13 called C tests: completed/filtered rides, damaged SRL1 recovery, invalid control timing and checkpoint failures, writer locking, malformed idle state, filtered/invalid GPS checkpoint deadlines and faults, out-of-order pause handling, close-error latching and pause before first fix.

## Commands actually executed

Run from the root of the reconstructed subset, with the original paths shown above:

```sh
src='apps/bike/record/src/spica_record.c apps/bike/gpx/src/spica_gpx.c apps/bike/storage/src/spica_storage.c apps/bike/record/tests/test_record.c'
inc='-Iapps/bike/record/include -Iapps/bike/gpx/include -Iapps/bike/storage/include -Iapps/bike/services/include'
for compiler in gcc clang; do
  "$compiler" -std=c99 -Wall -Wextra -Werror -pedantic -O2 $inc $src -lm -o "build/record-$compiler"
  "./build/record-$compiler"
done

clang -std=c99 -Wall -Wextra -Werror -pedantic -g -O1 \
  -fsanitize=address -fno-omit-frame-pointer $inc $src -lm -o build/record-asan
ASAN_OPTIONS=detect_leaks=1 ./build/record-asan

clang -std=c99 -Wall -Wextra -Werror -pedantic -g -O1 \
  -fsanitize=undefined -fno-sanitize-recover=all $inc $src -lm -o build/record-ubsan
./build/record-ubsan

for file in apps/bike/record/src/spica_record.c apps/bike/gpx/src/spica_gpx.c apps/bike/storage/src/spica_storage.c; do
  clang --analyze -std=c99 -Wall -Wextra -Werror -pedantic $inc "$file"
done
```

Compiler versions: **GCC 14.2.0**, **Clang 17.0.0**. The original C host test binary printed `Spica GPX persistent journal writer host tests: OK` in **all four executions** (GCC, Clang, Clang AddressSanitizer, Clang UndefinedBehaviorSanitizer). Static analysis of all three source implementations completed with no diagnostics: **PASS**.

Also actually executed `build/record-gcc --emit <temporary-host-directory>`. It wrote `complete.srl` (460 bytes) and `unfinished.srl` (288 bytes), both starting with the `SRL1` magic. These are host fixture generation checks, **not** physical media checks. Temporary files were cleaned up.

## Evidence level and outstanding work

This is **source-matched, genuinely linked host core test** evidence for recorder + GPX + storage. It is a meaningful step beyond the separately executed GPX-only and storage-only suites. It does **not** establish that the **complete** `make -C apps/bike/record test` target passes: other recorder modules and their original test binaries were not included in this subset. `make -C apps/bike/record integration` (owner/ride/SpicaBike/service-loop replay), root `make check`, `make doctor` and ARM cross-build were **NOT RUN**. No physical GT-I5700, microSD removal or power-loss, boot, install, flashing or recovery tests were performed; those remain **MANUAL**. GitHub Actions were intentionally **not triggered or awaited** due to exhausted quota.

WP-1-02 remains **PARTIAL**. Next agent-actionable verification: obtain a complete trusted checkout or source-verified full linked dependency set; execute original `make -C apps/bike/record test`, `make -C apps/bike/record integration` and `make check`; fix any actual failures. Do not infer an ARM build or hardware durability from these host results.
