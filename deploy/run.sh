#!/bin/bash
export LD_LIBRARY_PATH="$(dirname "$0")/libs:$LD_LIBRARY_PATH"
export QT_QPA_PLATFORM_PLUGIN_PATH="$(dirname "$0")/plugins/platforms"
exec "$(dirname "$0")/QtInstallerDemo" "$@"
