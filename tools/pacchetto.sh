#!/bin/bash
# I pacchetti pronti, in engine/build: tools/pacchetto.sh [linux] [debian] [windows]   (senza argomenti li fa tutti)
#   ali-di-rame-<versione>-linux-x86_64.tar.gz      si estrae e si avvia; porta con sé SDL3 e sndio (da tools/deps/sysroot)
#   ali-di-rame_<versione>_amd64.deb                per Debian 13 e derivate; SDL3 è quella del sistema
#   ali-di-rame-<versione>-windows-x86_64.zip       compilato da qui con llvm-mingw (tools/windows.cmake); porta con sé SDL3.dll
#   SHA256SUMS.txt                                  le impronte dei pacchetti di questa versione
# Ognuno si compila in una cartella sua e non contiene percorsi locali. Le date vengono dal commit: stesso commit, stessi file.
set -euo pipefail
umask 022
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"; LIB="$SYSROOT/lib/x86_64-linux-gnu"
USCITA="$RADICE/engine/build"; B="$USCITA/pacchetto"
V="$(sed -n 's/^project(ali-di-rame VERSION \([0-9.]*\).*/\1/p' "$RADICE/engine/CMakeLists.txt")"
SOURCE_DATE_EPOCH="$(git -C "$RADICE" log -1 --format=%ct)"; export SOURCE_DATE_EPOCH
DATA="$(date -u -d "@$SOURCE_DATE_EPOCH" +%F)"
PREFISSO="-ffile-prefix-map=$RADICE=."

pulito() { if command grep -rlaF "$RADICE" "$1" || command grep -rlaF "$HOME" "$1"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi; }
riempi() { sed -e "s/@VERSIONE@/$V/g" -e "s/@DATA@/$DATA/g" "$1"; }
# Il manuale, i dossier e la visione; le figure del README restano sul sito
documenti() {
  mkdir -p "$1/docs"; cp -r "$RADICE/docs/manuale" "$RADICE/docs/ricerca" "$RADICE/docs/00_VISIONE.md" "$1/docs/"; rm -rf "$1/docs/manuale/sorgente"
  find "$1/docs" -type d -exec chmod 755 {} +; find "$1/docs" -type f -exec chmod 644 {} +
}
dati() { mkdir -p "$1"; cp -r "$RADICE/data" "$1/"; find "$1/data" -type d -exec chmod 755 {} +; find "$1/data" -type f -exec chmod 644 {} +; }
licenze() { mkdir -p "$1"; install -m644 "$RADICE/engine/terzi/tomlplusplus/LICENSE" "$1/tomlplusplus.txt"; }
ACCANTO=(-DKOTS_DATI:STRING=data)      # nei pacchetti che si estraggono i dati stanno accanto al programma

linux() {
  local nome="ali-di-rame-$V-linux-x86_64"; local d="$B/$nome"
  cmake -S "$RADICE/engine" -B "$B/cmake" -G Ninja "${ACCANTO[@]}" -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_BUILD_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO" \
    -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc -Wl,--disable-new-dtags -Wl,-rpath,'\$ORIGIN/lib' -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake" --target ali-di-rame -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/lib" "$d/licenze"
  strip -o "$d/ali-di-rame" "$B/cmake/ali-di-rame"; chmod 755 "$d/ali-di-rame"; dati "$d"; licenze "$d/licenze"
  for l in libSDL3.so.0 libsndio.so.7; do cp -L "$LIB/$l" "$d/lib/$l"; chmod 644 "$d/lib/$l"; done
  install -m644 "$SYSROOT/share/doc/libsdl3-0/copyright" "$d/licenze/SDL3.txt"; install -m644 "$SYSROOT/share/doc/libsndio7.0/copyright" "$d/licenze/sndio.txt"
  install -m644 "$RADICE/LICENSE" "$RADICE/engine/piattaforma/emblema/ali-di-rame-256.png" "$d/"; riempi "$RADICE/engine/piattaforma/linux/LEGGIMI.txt" > "$d/LEGGIMI.txt"; documenti "$d"; pulito "$d"
  tar -C "$B" --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$SOURCE_DATE_EPOCH" -cf - "$nome" | gzip -9n > "$USCITA/$nome.tar.gz"
}

debian() {
  local d="$B/debian/radice" f="$RADICE/engine/piattaforma" doc
  cmake -S "$RADICE/engine" -B "$B/cmake-debian" -G Ninja -DKOTS_DATI:STRING=/usr/share/games/ali-di-rame/data -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO -fstack-protector-strong -fcf-protection" \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_EXE_LINKER_FLAGS="-pie -Wl,-z,relro,-z,now -Wl,--as-needed -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake-debian" --target ali-di-rame -j "${FILI:-8}" >/dev/null
  rm -rf "$B/debian"; mkdir -p "$d/DEBIAN" "$d/usr/games" "$B/debian/debian"; doc="$d/usr/share/doc/ali-di-rame"
  strip --remove-section=.comment --remove-section=.note -o "$d/usr/games/ali-di-rame" "$B/cmake-debian/ali-di-rame"; chmod 755 "$d/usr/games/ali-di-rame"
  dati "$d/usr/share/games/ali-di-rame"
  install -Dm644 "$f/debian/it.melchior.alidirame.desktop" "$d/usr/share/applications/it.melchior.alidirame.desktop"
  mkdir -p "$d/usr/share/metainfo" "$d/usr/share/man/man6"; riempi "$f/debian/it.melchior.alidirame.metainfo.xml" > "$d/usr/share/metainfo/it.melchior.alidirame.metainfo.xml"
  for n in 16 24 32 48 64 128 256; do install -Dm644 "$f/emblema/ali-di-rame-$n.png" "$d/usr/share/icons/hicolor/${n}x$n/apps/it.melchior.alidirame.png"; done
  riempi "$f/debian/ali-di-rame.6" | gzip -9n > "$d/usr/share/man/man6/ali-di-rame.6.gz"
  documenti "$B/debian/doc"; mkdir -p "$doc"; cp -r "$B/debian/doc/docs/." "$doc/"
  printf 'ali-di-rame (%s) stable; urgency=medium\n\n  * https://github.com/Indr1d-C0ld/Ali-di-Rame/releases/tag/v%s\n\n -- Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>  %s\n' "$V" "$V" "$(LC_ALL=C date -u -R -d "@$SOURCE_DATE_EPOCH")" | gzip -9n > "$doc/changelog.gz"
  { cat <<'C'
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: Ali di Rame
Source: https://github.com/Indr1d-C0ld/Ali-di-Rame
Comment: Le fotografie d'archivio dell'enciclopedia sono di pubblico dominio o
 con licenza Creative Commons; autore, licenza e modifiche di ognuna stanno
 nella voce «fotografie_archivio» e accanto alla figura.

Files: *
Copyright: 2026 Indr1d-C0ld
License: GPL-3
 On Debian systems, the full text is in /usr/share/common-licenses/GPL-3.

Files: engine/terzi/tomlplusplus/*
Copyright: Mark Gillard <mark.gillard@outlook.com.au>
License: Expat
C
    sed -e '1,/^Copyright/d' "$RADICE/engine/terzi/tomlplusplus/LICENSE" | sed -e '/./,$!d' -e 's/^$/./' -e 's/^/ /'; } > "$doc/copyright"
  chmod 644 "$doc/copyright" "$doc/changelog.gz"
  # le dipendenze di sistema le calcola dpkg-shlibdeps; SDL3 si dichiara a mano, perché qui sta nella cartella delle dipendenze e non nel sistema
  printf 'Source: ali-di-rame\n\nPackage: ali-di-rame\nArchitecture: amd64\n' > "$B/debian/debian/control"
  local dip; dip="$(cd "$B/debian" && dpkg-shlibdeps -O --ignore-missing-info -l"$LIB" radice/usr/games/ali-di-rame 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
  [[ "$dip" == *libc6* && "$dip" == *libstdc++6* ]] || { echo "dipendenze non trovate: $dip" >&2; exit 1; }
  [[ "$dip" == *libsdl3-0* ]] || dip="$dip, libsdl3-0 (>= 3.2.0)"
  cat > "$d/DEBIAN/control" <<C
Package: ali-di-rame
Version: $V
Architecture: amd64
Maintainer: Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>
Installed-Size: $(du -sk --apparent-size "$d/usr" | cut -f1)
Depends: $dip
Section: games
Priority: optional
Homepage: https://github.com/Indr1d-C0ld/Ali-di-Rame
Description: simulatore di volo della Grande Guerra sul fronte italiano
 Diciotto aerei del 1917-1918, ognuno fatto di pezzi che pesano, portano,
 bruciano e si staccano. Una carriera dentro una guerra che va avanti da
 sola, una scuola di volo, quattordici duelli storici, editor di missioni e campagne,
 enciclopedia di bordo, profili per joystick, mod.
 .
 Il gioco è in italiano e non usa la rete.
C
  (cd "$d" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums); find "$d" -type d -exec chmod 755 {} +; chmod 644 "$d"/DEBIAN/*; pulito "$d"
  dpkg-deb --root-owner-group -Zxz --build "$d" "$USCITA/ali-di-rame_${V}_amd64.deb" >/dev/null
}

windows() {
  local nome="ali-di-rame-$V-windows-x86_64"; local d="$B/$nome" m="${LLVM_MINGW:-$RADICE/tools/deps/windows/llvm-mingw}" s="${SDL3_MINGW:-$RADICE/tools/deps/windows/sdl3}"
  local vero; vero="$(readlink -f "$m")"
  cmake -S "$RADICE/engine" -B "$B/cmake-windows" -G Ninja "${ACCANTO[@]}" -DCMAKE_TOOLCHAIN_FILE="$RADICE/tools/windows.cmake" -DCMAKE_CXX_FLAGS="$PREFISSO -ffile-prefix-map=$vero=llvm-mingw" >/dev/null
  cmake --build "$B/cmake-windows" --target ali-di-rame -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/licenze"
  "$m/bin/x86_64-w64-mingw32-strip" -o "$d/ali-di-rame.exe" "$B/cmake-windows/ali-di-rame.exe"; dati "$d"; licenze "$d/licenze"
  "$m/bin/x86_64-w64-mingw32-strip" -o "$d/SDL3.dll" "$s/bin/SDL3.dll"
  local estranee; estranee="$(for f in "$d"/*.exe "$d"/*.dll; do "$m/bin/llvm-objdump" -p "$f" | sed -n 's/.*DLL Name: //p'; done | sort -uf | command grep -viE '^(SDL3|KERNEL32|USER32|GDI32|SHELL32|ADVAPI32|OLE32|OLEAUT32|IMM32|SETUPAPI|VERSION|WINMM|msvcrt)\.dll$|^api-ms-win-crt-' || true)"
  [[ -z "$estranee" ]] || { echo "DLL che non sono di Windows: $estranee" >&2; exit 1; }
  documenti "$d"; cp "$RADICE/LICENSE" "$d/LICENSE.txt"; cp "$s/LICENSE.txt" "$d/licenze/SDL3.txt"
  cp "$m/LICENSE.TXT" "$d/licenze/LLVM-libcxx.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt" "$d/licenze/mingw-w64.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt" "$d/licenze/winpthreads.txt"
  riempi "$RADICE/engine/piattaforma/windows/LEGGIMI.txt" | sed 's/$/\r/' | { printf '\xef\xbb\xbf'; cat; } > "$d/LEGGIMI.txt"; pulito "$d"
  if command grep -rlaF "$vero" "$d"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi
  python3 - "$B" "$nome" "$USCITA/$nome.zip" <<'Q'
import os, pathlib, sys, time, zipfile
base, nome, uscita = sys.argv[1:]; quando = time.gmtime(int(os.environ["SOURCE_DATE_EPOCH"]))[:6]
with zipfile.ZipFile(uscita, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for f in sorted(p for p in pathlib.Path(base, nome).rglob("*") if p.is_file()):
        i = zipfile.ZipInfo(f.relative_to(base).as_posix(), quando); i.compress_type = zipfile.ZIP_DEFLATED; i.create_system = 3; i.external_attr = 0o100644 << 16
        z.writestr(i, f.read_bytes())
Q
}

[[ $# -gt 0 ]] || set -- linux debian windows
for a in "$@"; do case "$a" in linux|debian|windows) "$a";; *) echo "pacchetto sconosciuto: $a" >&2; exit 2;; esac; done
cd "$USCITA"; shopt -s nullglob; sha256sum "ali-di-rame-$V-"*.tar.gz "ali-di-rame_${V}_"*.deb "ali-di-rame-$V-"*.zip | tee SHA256SUMS.txt
