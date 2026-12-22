#!/usr/bin/env bash
# Delta XI: apt-get for CI with network timeouts and retries. A stalled mirror once held a
# main run for the job's whole 12 minutes (run 51089604001); a stall now fails within
# minutes and is retried. Installs exactly the packages named, as before.
set -uo pipefail
opts=(-o Acquire::Retries=3 -o Acquire::http::Timeout=30 -o Acquire::https::Timeout=30 -o DPkg::Lock::Timeout=120)
for attempt in 1 2 3; do
    if timeout 150 sudo apt-get "${opts[@]}" update -q &&
       timeout 240 sudo DEBIAN_FRONTEND=noninteractive apt-get "${opts[@]}" install -y -q "$@"; then
        exit 0
    fi
    echo "apt-get attempt $attempt failed; retrying" >&2
    sleep $((attempt * 5))
done
exit 1
