#!/usr/bin/env bash
set -euo pipefail

SOURCE="$HOME/OUTLAND/wiki"
TARGET="$HOME/OUTLAND.wiki"

if [ ! -d "$SOURCE" ]; then
    echo "Source wiki not found."
    exit 1
fi

if [ ! -d "$TARGET/.git" ]; then
    git clone \
      https://github.com/kayakcrasher/OUTLAND.wiki.git \
      "$TARGET"
fi

if [ -n "$(git -C "$TARGET" status --porcelain)" ]; then
    echo "Wiki has uncommitted changes. Review first."
    exit 1
fi

git -C "$TARGET" pull --ff-only origin master

cp -a "$SOURCE/." "$TARGET/"

git -C "$TARGET" add -A
git -C "$TARGET" diff --cached --check
git -C "$TARGET" diff --cached --stat

if git -C "$TARGET" diff --cached --quiet; then
    echo "Wiki already synchronized."
else
    git -C "$TARGET" commit -m "Synchronize OUTLAND encyclopedia"
    git -C "$TARGET" push origin master
fi

echo "OUTLAND wiki synchronized."
