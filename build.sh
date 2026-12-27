#!/bin/bash

set -e

function usage() {
  echo "Usage: $(basename $0) { configure | build | clean }"
  exit 1
}

[ -n "$1" ] || usage

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/linux"

while [ -n "$1" ]; do
  case "$1" in
    configure)
      echo "Configuring ..."
      cmake -S "${ROOT}" -B "${BUILD_DIR}" -DPTLIB_BUILD_SAMPLES=ON
      echo "=========================================================================="
      ;;
    build)
      if [ ! -f "${BUILD_DIR}/CMakeCache.txt" ]; then
        echo "CMakeCache.txt not found."
        $0 configure
      fi
      echo "Building the project..."
      cmake --build "${BUILD_DIR}" -j $(nproc)
      echo "=========================================================================="
      ;;
    clean)
      echo "Cleaning the project..."
      rm -rf "${BUILD_DIR}"
      ;;
    *)
      echo "Unknown command: $1"
      usage
      ;;
  esac
  shift
done
