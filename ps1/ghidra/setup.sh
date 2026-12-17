#!/usr/bin/env bash
# Install pinned upstream binaries into a user-selected, private tool directory.
set -euo pipefail
root="$(realpath -m "${1:?usage: bash setup.sh /absolute/private/tool-dir}")"
mkdir -p "$root"
cd "$root"
fetch() {
  local file="$1" url="$2" sha="$3"
  if [[ ! -f "$file" ]]; then
    curl --fail --location --retry 2 --output "$file.part" "$url"
    mv "$file.part" "$file"
  fi
  echo "$sha  $file" | sha256sum -c -
}
command -v javac >/dev/null || { echo 'Install a full JDK 21 (not only a JRE).' >&2; exit 1; }
fetch ghidra.zip https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_12.1.2_build/ghidra_12.1.2_PUBLIC_20260605.zip b62e81a0390618466c019c60d8c2f796ced2509c4c1aea4a37644a77272cf99d
fetch psx.zip https://github.com/lab313ru/ghidra_psx_ldr/releases/download/2026.11.29/ghidra_12.1.2_PUBLIC_20261129_ghidra_psx_ldr.zip c58df9e1161eda062ce4ab80f27e48632faaeffcd2cb9a79556e8ce6b258700d
unzip -qo ghidra.zip
unzip -qo psx.zip -d ghidra_12.1.2_PUBLIC/Ghidra/Extensions
python3 -m venv venv
venv/bin/python -m pip install --no-index --find-links ghidra_12.1.2_PUBLIC/Ghidra/Features/PyGhidra/pypkg/dist pyghidra==3.1.0
printf 'export GHIDRA_INSTALL_DIR=%q\n' "$root/ghidra_12.1.2_PUBLIC"
printf 'source %q\n' "$root/venv/bin/activate"
