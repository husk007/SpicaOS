#!/usr/bin/env bash
# Shared offline validators used by scripts/check.sh and deterministic fixtures.

preflight_fail() {
  printf 'preflight: %s\n' "$*" >&2
  return 1
}

preflight_value() {
  local file="$1" key="$2" count value
  count="$(awk -F= -v key="$key" '$1 == key {count++} END {print count + 0}' "$file")"
  [[ "$count" == "1" ]] || return 1
  value="$(awk -F= -v key="$key" '$1 == key {sub(/^[^=]*=/, ""); print; exit}' "$file")"
  [[ -n "$value" ]] || return 1
  printf '%s\n' "$value"
}

preflight_validate_versions() {
  local file="$1" key value
  local git_refs=(SPICA_KERNEL_REF OPENFIMG_REF SPICA_DEVICE_REF)
  local repo_keys=(SPICA_KERNEL_REPO OPENFIMG_REPO SPICA_DEVICE_REPO BUILDROOT_REPO)

  [[ -f "$file" ]] || { preflight_fail "missing versions file: $file"; return 1; }

  for key in "${repo_keys[@]}"; do
    value="$(preflight_value "$file" "$key")" || {
      preflight_fail "$key must appear exactly once with a value"
      return 1
    }
    [[ "$value" =~ ^https://github\.com/[A-Za-z0-9._-]+/[A-Za-z0-9._-]+(\.git)?$ ]] || {
      preflight_fail "$key must be an explicit GitHub HTTPS repository URL"
      return 1
    }
  done

  for key in "${git_refs[@]}"; do
    value="$(preflight_value "$file" "$key")" || {
      preflight_fail "$key must appear exactly once with a value"
      return 1
    }
    [[ "$value" =~ ^[0-9a-f]{40}$ ]] || {
      preflight_fail "$key must be pinned to a full 40-character commit SHA"
      return 1
    }
  done

  value="$(preflight_value "$file" BUILDROOT_REF)" || {
    preflight_fail "BUILDROOT_REF must appear exactly once with a value"
    return 1
  }
  [[ "$value" =~ ^[0-9]{4}\.[0-9]{2}(\.[0-9]+)?$ ]] || {
    preflight_fail "BUILDROOT_REF must be pinned to a numbered Buildroot release"
    return 1
  }
}

preflight_require_line() {
  local file="$1" expected="$2"
  grep -Fqx "$expected" "$file" || {
    preflight_fail "missing required config line in $file: $expected"
    return 1
  }
}

preflight_validate_buildroot() {
  local file="$1"
  [[ -f "$file" ]] || { preflight_fail "missing Buildroot config: $file"; return 1; }

  preflight_require_line "$file" 'BR2_arm=y' || return 1
  preflight_require_line "$file" 'BR2_arm1176jzf_s=y' || return 1
  preflight_require_line "$file" 'BR2_ARM_EABI=y' || return 1
  preflight_require_line "$file" 'BR2_ARM_FPU_VFPV2=y' || return 1
  preflight_require_line "$file" 'BR2_TOOLCHAIN_BUILDROOT_UCLIBC=y' || return 1
  preflight_require_line "$file" 'BR2_GCC_VERSION_12_X=y' || return 1
  preflight_require_line "$file" 'BR2_BINUTILS_VERSION_2_40_X=y' || return 1
  preflight_require_line "$file" 'BR2_REPRODUCIBLE=y' || return 1
  preflight_require_line "$file" 'BR2_KERNEL_HEADERS_VERSION=y' || return 1
  preflight_require_line "$file" 'BR2_DEFAULT_KERNEL_VERSION="3.0.101"' || return 1
  preflight_require_line "$file" 'BR2_PACKAGE_HOST_LINUX_HEADERS_CUSTOM_3_0=y' || return 1
  preflight_require_line "$file" 'BR2_INIT_BUSYBOX=y' || return 1
  preflight_require_line "$file" '# BR2_UCLIBC_INSTALL_UTILS is not set' || return 1
  preflight_require_line "$file" 'BR2_TARGET_ROOTFS_CPIO=y' || return 1

  if grep -Eq '^BR2_TOOLCHAIN_BUILDROOT_(GLIBC|MUSL)=y$' "$file"; then
    preflight_fail "Buildroot libc changed away from the pinned uClibc baseline"
    return 1
  fi
  if grep -Eq '^BR2_GCC_VERSION_(11_X|13_X)=y$' "$file"; then
    preflight_fail "Buildroot GCC changed away from the pinned 12.x baseline"
    return 1
  fi
  if grep -Eq '^BR2_BINUTILS_VERSION_(2_39_X|2_41_X)=y$' "$file"; then
    preflight_fail "Buildroot binutils changed away from the pinned 2.40 baseline"
    return 1
  fi
}

preflight_validate_required_paths() {
  local root="$1" path
  local required=(
    .gitignore
    Makefile
    AGENTS.md
    README.md
    ROADMAP.md
    config/buildroot_defconfig
    config/versions.env
    apps/bike/README.md
    apps/bike/services/README.md
    apps/bike/services/Makefile
    apps/bike/services/include/spica_services.h
    apps/bike/services/src/spica_services.c
    apps/bike/services/sim/spica_sim.h
    apps/bike/services/sim/spica_sim.c
    apps/bike/services/tests/test_services.c
    docs/ARCHITECTURE.md
    docs/BIKE_COMPUTER.md
    docs/BRINGUP.md
    docs/HARDWARE.md
    docs/KERNEL_TOOLCHAIN.md
    docs/SOURCES.md
    docs/STATUS.md
    rootfs/overlay/etc/init.d/S10spicaos
    rootfs/overlay/etc/motd
    rootfs/overlay/usr/bin/spica-info
    scripts/build-kernel.sh
    scripts/build-rootfs.sh
    scripts/check.sh
    scripts/doctor.sh
    scripts/fetch-sources.sh
    scripts/lib/preflight.sh
    scripts/package-artifacts.sh
    scripts/rootfs-manifest.sh
    tests/preflight.sh
    tests/rootfs-manifest.sh
    tests/fixtures/buildroot-valid.config
    tests/fixtures/buildroot-invalid.config
    tests/fixtures/versions-valid.env
    tests/fixtures/versions-invalid.env
  )

  for path in "${required[@]}"; do
    [[ -e "$root/$path" ]] || {
      preflight_fail "required repository path is missing: $path"
      return 1
    }
  done
}

preflight_validate_generated_ignores() {
  local root="$1" tracked
  command -v git >/dev/null 2>&1 || {
    preflight_fail "git is required for generated-directory checks"
    return 1
  }

  git -C "$root" rev-parse --is-inside-work-tree >/dev/null 2>&1 || {
    preflight_fail "repository root is not a Git work tree"
    return 1
  }

  git -C "$root" check-ignore -q --no-index out/.preflight-probe || {
    preflight_fail "out/ is not ignored by Git"
    return 1
  }
  git -C "$root" check-ignore -q --no-index sources/.preflight-probe || {
    preflight_fail "sources/ is not ignored by Git"
    return 1
  }

  tracked="$(git -C "$root" ls-files -- out sources)"
  [[ -z "$tracked" ]] || {
    preflight_fail "generated files are tracked under out/ or sources/: $tracked"
    return 1
  }
}
