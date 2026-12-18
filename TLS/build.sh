#!/bin/bash
set -eu
mkdir "$1/arm"
tar xf TLS/bearssl-0.6.tar.xz --strip-components=1 -C "$1"
python3 TLS/stack.py "$1"
cd "$1/arm"
find ../src -name '*.c' | xargs -P6 -n8 arm-none-eabi-gcc -DBR_USE_UNIX_TIME=0 -DBR_USE_URANDOM=0 -mcpu=cortex-m3 -mthumb -Os -fstack-usage -fno-strict-aliasing -ffunction-sections -fdata-sections -I../inc -I../src -c
arm-none-eabi-ar rcs ../bear.a *.o
