.PHONY: help check host-test doctor fetch rootfs kernel package clean distclean

help:
	@printf '%s\n' \
	  'SpicaOS build targets:' \
	  '  make check    - validate repository scripts/config invariants' \
	  '  make host-test - run all apps/bike host unit and integration suites (needs cc, make)' \
	  '  make doctor   - check host dependencies' \
	  '  make fetch    - fetch pinned upstream sources' \
	  '  make rootfs   - build minimal ARMv6 Buildroot userspace' \
	  '  make kernel   - build GT-I5700 kernel using the Buildroot toolchain' \
	  '  make package  - collect non-flashable artifacts + SHA-256 manifest' \
	  '  make clean    - remove build outputs, keep source checkouts' \
	  '  make distclean - remove build outputs and fetched sources'

check:
	@bash ./scripts/check.sh

host-test:
	@set -e; for d in apps/bike/*/; do if grep -q '^test:' $$d/Makefile 2>/dev/null; then echo "== $$d"; $(MAKE) -C $$d test; fi; done; $(MAKE) -C apps/bike/record integration

doctor:
	@bash ./scripts/doctor.sh

fetch:
	@bash ./scripts/fetch-sources.sh

rootfs: fetch
	@bash ./scripts/build-rootfs.sh

kernel: fetch
	@bash ./scripts/build-kernel.sh

package:
	@bash ./scripts/package-artifacts.sh

clean:
	rm -rf out

distclean: clean
	rm -rf sources
