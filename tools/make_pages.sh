#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Felucca-TTS contributors
# Felucca-TTS: the install site (GitHub Pages), as Felucca's: web/make_site.py's installer, editor and package, plus
# the browser emulator in webapp/try, and words/ (the FM-1 Screen Reader's words files, web/words). Run it after the firmware and the emulator are built:
#   ./build.sh --release 1.8.3-tts          (or tools/build.py --release ..., as BUILDING.md)
#   web/emu/build.sh
#   tools/make_pages.sh 1.8.3-tts           -> build/site (serve it: python3 -m http.server -d build/site 8791)
#   tools/make_pages.sh 1.8.3-tts --publish -> also commits build/site to the gh-pages branch and pushes it
#   (PYTHON=python on Windows' Git Bash, where python3 is the Store's stub)
# The gh-pages branch holds the site alone (no history of the source). Pages serves it from that branch's root.
set -e
cd "$(dirname "$0")/.."
V="${1:?usage: tools/make_pages.sh VERSION [--publish]  (VERSION as given to build.sh --release)}"
PKG="build/felucca-$V.fwsc"
[ -f "$PKG" ] || { echo "make_pages: no $PKG (./build.sh --release $V first)"; exit 1; }
rm -rf build/site
"${PYTHON:-python3}" web/make_site.py "$PKG" "$V" build/site
if [ -f build/emu/felucca.wasm ]; then
    mkdir -p build/site/webapp/try
    cp -r build/emu/index.html build/emu/worklet.js build/emu/felucca.wasm build/emu/fonts build/site/webapp/try/
else
    echo "make_pages: no build/emu (web/emu/build.sh): the site has no emulator"
fi
mkdir -p build/site/words                       # the FM-1 Screen Reader's words files, every one (a device
cp web/words/*.json build/site/words/            # in the wild links to the one it was built with: never remove one)
touch build/site/.nojekyll                       # (Pages serves the files as they are)
[ "$2" = "--publish" ] || exit 0

SRC=$(git rev-parse --short HEAD)
rm -rf build/pages
git worktree prune
if git rev-parse --verify -q gh-pages >/dev/null || git fetch -q origin gh-pages:gh-pages 2>/dev/null; then
    git worktree add -q build/pages gh-pages
else
    git worktree add -q --orphan -b gh-pages build/pages
fi
(cd build/pages && git rm -rq --ignore-unmatch . && cp -r ../site/. . && git add -A -f . &&
 git commit -qm "Install site: Felucca-TTS $V (from $SRC)" && git push -q -u origin gh-pages)
git worktree remove --force build/pages
echo "make_pages: gh-pages updated with $V (from $SRC)"
