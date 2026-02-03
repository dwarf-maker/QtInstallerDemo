#!/bin/bash
export DEBIAN_FRONTEND=noninteractive
export PYTHONUNBUFFERED=1
export stdbuf=1

CANCEL_FILE="/tmp/cancel_install"

total=$#
i=0

for pkg in "$@"; do
    if [ -f "$CANCEL_FILE" ]; then
        echo "CANCELED"
        exit 1
    fi

    i=$((i+1))
    echo "PROGRESS:$i:$total:$pkg"
    echo " " >&2

    dpkg -i "$pkg"

    if [ -f "$CANCEL_FILE" ]; then
        echo "CANCELED"
        exit 1
    fi
done

exit 0


