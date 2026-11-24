#!/usr/bin/env bash
# Follows the quickstart (docs/quickstart.md) like a user: installs its dependencies on Ubuntu, then builds and runs its
# project with FetchContent, and with find_package after installing wuzp, with the commands and files of the page, and
# compares the output of the program with the one that the page shows (docs/quickstart/output.txt).
#
# It runs as root in a fresh, plain Ubuntu container, not in the dev container, which also has the dependencies of the
# tests, so that it fails if the quickstart misses one. Run it locally with ci/local.sh quickstart, not on the host,
# which it would change. It differs from the page only where the container requires it: without sudo, apt-get without
# the recommended packages instead of apt, and the checkout instead of a download or clone of wuzp, so that it tests this
# commit.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

export CMAKE_BUILD_PARALLEL_LEVEL=${WUZP_JOBS:-$(getconf _NPROCESSORS_ONLN)}

# The packages of the page's `sudo apt install`, without the recommended packages, so that the documented ones must
# suffice. The page has one such line, with nothing but package names: an option, a comment or a line continuation would
# not be read as a shell reads it, so it fails here.
mapfile -t APT_LINES < <(sed -n 's/^ *sudo apt install //p' docs/quickstart.md)
if [[ ${#APT_LINES[@]} -ne 1 ]]; then
  echo "docs/quickstart.md must have one line 'sudo apt install <packages>', it has ${#APT_LINES[@]}." >&2
  exit 1
fi
read -ra PACKAGES <<< "${APT_LINES[0]}"
for PACKAGE in "${PACKAGES[@]}"; do
  # The characters of Debian package names.
  if [[ ! ${PACKAGE} =~ ^[a-z0-9][a-z0-9.+-]+$ ]]; then
    echo "The 'sudo apt install' line of docs/quickstart.md lists '${PACKAGE}', which is not a package name." >&2
    exit 1
  fi
done
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install --yes --no-install-recommends "${PACKAGES[@]}"

WUZP_SOURCE_DIR=${PWD}

# Creates the project of the quickstart with the given CMakeLists.txt in a new directory, builds and runs it there, and
# compares its output with the expected one.
build_and_run() {
  local project_dir=$1
  local cmake_lists=$2
  shift 2
  echo "=== ${project_dir}"
  rm -rf "${project_dir}"
  mkdir -p "${project_dir}"
  cp "${cmake_lists}" "${project_dir}/CMakeLists.txt"
  cp examples/quantity.cpp "${project_dir}/quantity.cpp"
  (
    cd "${project_dir}"
    cmake -S . -B build "$@"
    cmake --build build
    ./build/quantity | tee output.txt
    if ! diff -u "${WUZP_SOURCE_DIR}/docs/quickstart/output.txt" output.txt; then
      echo "The output of the program (+) differs from docs/quickstart/output.txt (-), which the quickstart shows." >&2
      exit 1
    fi
  )
}

# FetchContent, before installing wuzp, so that it cannot use the installed package. FETCHCONTENT_SOURCE_DIR_WUZP replaces
# the download with the checkout.
build_and_run build/quickstart/fetchcontent docs/quickstart/fetchcontent/CMakeLists.txt \
  -D FETCHCONTENT_SOURCE_DIR_WUZP="${WUZP_SOURCE_DIR}"

# find_package: wuzp configured with the defaults and installed into the default prefix, which the project finds without
# options. The page's commands configure and install a clone, `cmake -S wuzp -B wuzp/build` and
# `sudo cmake --install wuzp/build`.
cmake -S . -B build/quickstart/wuzp
cmake --install build/quickstart/wuzp
build_and_run build/quickstart/find_package docs/quickstart/find_package/CMakeLists.txt
