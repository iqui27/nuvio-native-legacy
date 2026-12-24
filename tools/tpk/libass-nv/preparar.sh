# Sourced by tools/tpk.sh and tools/tpk/x64.sh, from the repo root, with $CACHE set.
# Leaves $CACHE/src/libass-nv ready for deps.sh and defines NV_ASS_STAMP.
# libass PATCHED for the TV (tools/tpk/libass-nv/patches): ARMv7 NEON bitmap
# engine, blur threads, dialogue opacity. The patches are applied HERE, on the host (the
# build image has no `patch`), to a fresh copy of the 0.17.5 tarball in
# $CACHE/src/libass-nv; deps.sh builds a copy of that tree. The stamp is the
# hash of the patches: change a patch and libass (only libass) is rebuilt.
# Extra CFLAGS for libass only (tools/tpk/libass-nv/cflags, plan Step 2) are part of the stamp.
NV_ASS_STAMP=$(cat tools/tpk/libass-nv/patches/*.patch tools/tpk/libass-nv/cflags | { sha256sum 2>/dev/null || shasum -a 256; } | cut -d' ' -f1)
if [ "$(cat "$CACHE/src/libass-nv/.nv-stamp" 2>/dev/null)" != "$NV_ASS_STAMP" ]; then
  echo "[deps] libass 0.17.5 + tools/tpk/libass-nv/patches"
  mkdir -p "$CACHE/src"
  [ -f "$CACHE/src/libass-0.17.5.tar.xz" ] ||
    { curl -fsSL https://github.com/libass/libass/releases/download/0.17.5/libass-0.17.5.tar.xz -o "$CACHE/src/libass-0.17.5.tar.xz.tmp" &&
      mv "$CACHE/src/libass-0.17.5.tar.xz.tmp" "$CACHE/src/libass-0.17.5.tar.xz"; }
  rm -rf "$CACHE/src/libass-nv"; mkdir -p "$CACHE/src/libass-nv"
  tar xJf "$CACHE/src/libass-0.17.5.tar.xz" -C "$CACHE/src/libass-nv" --strip-components=1
  for p in tools/tpk/libass-nv/patches/*.patch; do
    patch -d "$CACHE/src/libass-nv" -p1 -s --forward < "$p" || { echo "libass patch falhou: $p" >&2; exit 1; }
  done
  tr -d '\n' < tools/tpk/libass-nv/cflags > "$CACHE/src/libass-nv/.nv-cflags"
  printf "%s" "$NV_ASS_STAMP" > "$CACHE/src/libass-nv/.nv-stamp"
fi
