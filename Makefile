.PHONY: help check doctor fetch rootfs kernel package clean distclean

help:
	@printf '%s\n' \
	  'SpicaOS build targets:' \
	  '  make check    - validate repository scripts/config invariants' \
	  '  make doctor   - check host dependencies' \
	  '  make fetch    - fetch pinned upstream sources' \
	  '  make rootfs   - build minimal ARMv6 Buildroot userspace' \
	  '  make kernel   - build GT-I5700 kernel using the Buildroot toolchain' \
	  '  make package  - collect non-flashable artifacts + SHA-256 manifest' \
	  '  make clean    - remove build outputs, keep source checkouts' \
	  '  make distclean - remove build outputs and fetched sources'

check:
	@./scripts/check.sh

doctor:
	@./scripts/doctor.sh

fetch:
	@./scripts/fetch-sources.sh

rootfs: fetch
	@./scripts/build-rootfs.sh

kernel: fetch
	@./scripts/build-kernel.sh

package:
	@./scripts/package-artifacts.sh

clean:
	rm -rf out

distclean: clean
	rm -rf sources
