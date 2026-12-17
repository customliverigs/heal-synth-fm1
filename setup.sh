#!/bin/sh
set -eu
cd "$(dirname "$0")"
base=.vendor/fm1-base
mkdir -p .vendor
git clone --no-checkout https://github.com/charlesvestal/fm1-base.git "$base"
git -C "$base" checkout --detach 21a823bd65234a5150906ca42cd09bba7800af31
git -C "$base" submodule update --init --recursive
git -C "$base" apply "$PWD/tools/rescan.patch"
