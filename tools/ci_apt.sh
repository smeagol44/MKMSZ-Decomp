#!/usr/bin/env bash
# Delta XI: apt-get for CI with network timeouts and retries. A stalled mirror once held a
# main run for the job's whole 12 minutes (run 51089604001); a stall now fails within
# minutes and is retried. Installs exactly the packages named, as before.
#
# With APT_DEBS set, downloaded packages are kept in that directory, which the workflow
# caches per runner image. apt still reads fresh package lists and checks every kept file
# against their hashes; it only skips downloading a file it already holds.
set -uo pipefail
opts=(-o Acquire::Retries=3 -o Acquire::http::Timeout=30 -o Acquire::https::Timeout=30 -o DPkg::Lock::Timeout=120)
if [ -n "${APT_DEBS:-}" ]; then
    mkdir -p "$APT_DEBS/partial"
    opts+=(-o "Dir::Cache::archives=$APT_DEBS")
fi
status=1
for attempt in 1 2 3; do
    if timeout 150 sudo apt-get "${opts[@]}" update -q &&
       timeout 240 sudo DEBIAN_FRONTEND=noninteractive apt-get "${opts[@]}" install -y -q "$@"; then
        status=0
        break
    fi
    echo "apt-get attempt $attempt failed; retrying" >&2
    sleep $((attempt * 5))
done
if [ -n "${APT_DEBS:-}" ]; then
    sudo rm -rf "$APT_DEBS/partial" "$APT_DEBS/lock"
    sudo chown -R "$(id -u):$(id -g)" "$APT_DEBS"
fi
exit $status
