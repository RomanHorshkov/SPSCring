#!/usr/bin/env bash
# kyr_code_style.sh [--explain [RULE] | --list] [--ref <commit>] [--out <dir>] — thin wrapper: the code style check is the pinned
# kyr-build's (share/kyr_code_style.sh, reading code_style.cfg at the root; share/code_style/README.md), never a copy here.
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export ROOT_DIR
for d in "${KYR_BUILD_DIR:-}" "${ROOT_DIR}/build/sysroot/share/kyr-build" /usr/local/share/kyr-build; do
    [[ -n "${d}" && -x "${d}/kyr_code_style.sh" ]] && exec "${d}/kyr_code_style.sh" "$@"
done
printf 'kyr-build 3.2.0 or later not found: run ./utils/deps.sh sysroot\n' >&2
exit 2
