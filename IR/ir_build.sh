#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
export PATH="$PATH:/workspace/.sandwitch-arm/usr/bin"
python3 tools/build_gzip.py >&2
out=$(mktemp -d)
echo "$out"
bash TLS/build.sh "$out"
python3 -c 'import secrets;print(",".join(map(str,secrets.token_bytes(32))))' > "$out/seed.inc"
ln -s "$PWD/Inc/sx1278.h" "$out/SX1278.h"
arm-none-eabi-gcc -I"$out" -I"$out/inc" -mcpu=cortex-m3 -mthumb -Og -g -ffunction-sections -fdata-sections -fcommon -fpermissive -DSTM32F103xE -DUSE_HAL_DRIVER '-D__weak=__attribute__((weak))' '-D__packed=__attribute__((__packed__))' -IInc -IDrivers/STM32F1xx_HAL_Driver/Inc -IDrivers/STM32F1xx_HAL_Driver/Inc/Legacy -IDrivers/CMSIS/Device/ST/STM32F1xx/Include -IDrivers/CMSIS/Include --specs=nano.specs --specs=nosys.specs $(find Src Drivers IR -name '*.c' | sort) startup/*.s "$out/bear.a" -TSTM32F103VETx_FLASH.ld -Wl,--gc-sections -lm -o "$out/fw.elf"
arm-none-eabi-size "$out/fw.elf"
arm-none-eabi-objcopy -O ihex "$out/fw.elf" "$out/fw.hex"
arm-none-eabi-objdump -h "$out/fw.elf" | head -18
arm-none-eabi-objcopy -O binary "$out/fw.elf" "$out/fw.bin"
if (( $(stat -c%s "$out/fw.bin") > 0x08070000-0x0800a000 )); then
  echo "Firmware overlaps the IR storage area" >&2
  exit 1
fi
