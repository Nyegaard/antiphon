#!/bin/sh
# What is new in the two choirs?             ./update.sh
# Take over the newest of one of them:       ./update.sh evensong      (or throng)
# Then build, run the checks, and commit the new pin
set -e
cd "$(dirname "$0")"
for part in evensong throng; do
    git -C "parts/$part" fetch --quiet origin
    new=$(git -C "parts/$part" log --oneline HEAD..origin/main)
    if [ -z "$new" ]; then echo "$part: nothing new"; continue; fi
    echo "$part:"; echo "$new" | sed 's/^/    /'
    if [ "$1" = "$part" ]; then git -C "parts/$part" checkout --quiet --detach origin/main; git add "parts/$part"; echo "    taken over"; fi
done
