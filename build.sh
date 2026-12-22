#!/bin/sh
# Builds NOEL-1:  ./build.sh                 build/noel1.fwsc, a development build
#                 ./build.sh --release X.Y   build/noel1-X.Y.fwsc
#                 ./build.sh --host          the simulator
# The build tool and the platform are GOA-1's copy of fm1-base, in ../goa1 (or $FM1_BASE). When there is none, as on
# GitHub (.github/workflows/release.yml), the commit below is fetched there.
set -eu
cd "$(dirname "$0")"
BASE_URL=https://github.com/fabianv78/goa1
BASE_COMMIT=d82a340f061fec0cfb1df18d6c3b90ddda412b9c
BASE=${FM1_BASE:-../goa1}

if [ ! -e "$BASE" ]; then
    echo "build.sh: fetching $BASE_URL at $BASE_COMMIT into $BASE"
    git init -q "$BASE"
    git -C "$BASE" fetch -q --depth 1 "$BASE_URL" "$BASE_COMMIT"
    git -C "$BASE" -c advice.detachedHead=false checkout -q FETCH_HEAD
    git -C "$BASE" submodule update -q --init --depth 1
fi
[ "$(git -C "$BASE" rev-parse HEAD)" = "$BASE_COMMIT" ] ||
    echo "build.sh: note: $BASE is not at $BASE_COMMIT, the commit GitHub builds with" >&2

PY=$BASE/.venv/bin/python                # (setup_toolchain.sh makes it; on GitHub: the runner's, with Pillow)
[ -x "$PY" ] || PY=python3
exec "$PY" "$BASE/tools/build.py" . "$@"
