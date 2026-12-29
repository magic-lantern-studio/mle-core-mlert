#!/bin/sh
# Check the local API reference without building or installing the libraries.
set -eu

src=$(cd "$(dirname "$0")/../../linux" && pwd)
build=$(mktemp -d "${TMPDIR:-/tmp}/mlert-docs.XXXXXXXX")
trap 'rm -rf "$build"' EXIT

cmake -S "$src" -B "$build"
cmake --build "$build" --target docs

for flavor in runtime inventor rehearsal; do
    ref="$build/docs/$flavor"
    test -s "$ref/html/index.html"
    test -s "$ref/man/man3/MleScheduler.3"
    test -s "$ref/man/man3/MleActor.3"
    test -s "$ref/man/man3/MleSet.3"
done

# Workprints support editing. Only the rehearsal player supports picking.
docs="$build/docs"
if grep -q MleActor::resolveEdit "$docs/runtime/man/man3/MleActor.3"; then exit 1; fi
grep -q MleActor::resolveEdit "$docs/inventor/man/man3/MleActor.3"
grep -q MleActor::resolveEdit "$docs/rehearsal/man/man3/MleActor.3"
if grep -q MleSet::pick "$docs/inventor/man/man3/MleSet.3"; then exit 1; fi
grep -q MleSet::pick "$docs/rehearsal/man/man3/MleSet.3"
test -s "$docs/rehearsal/man/man3/player.h.3"
test ! -e "$docs/inventor/man/man3/player.h.3"
test ! -e "$docs/runtime/man/man3/player.h.3"
