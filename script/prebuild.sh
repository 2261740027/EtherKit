echo "pre build script started"

secondary_path=$1

# Used in multicore projects with heterogeneous cores. For more information, see Getting Started with Flexible Software Package.
if [ -d ../rz/fsp/src/bsp/mcu/all/cr ]; then
  if [ -f $secondary_path/secondary_CA55.bin ] && [ -s $secondary_path/secondary_CA55.bin ]; then
    arm-none-eabi-objcopy -I binary -O elf32-littlearm -B arm --rename-section .data=.secondary,alloc,data,readonly,load,contents $secondary_path/secondary_CA55.bin $secondary_path/secondary_aarch32_CA55.o
  fi
  if [ -f $secondary_path/secondary_noncache_CA55.bin ] && [ -s $secondary_path/secondary_noncache_CA55.bin ]; then
    arm-none-eabi-objcopy -I binary -O elf32-littlearm -B arm --rename-section .data=.secondary_noncache,alloc,data,readonly,load,contents $secondary_path/secondary_noncache_CA55.bin $secondary_path/secondary_noncache_aarch32_CA55.o
  fi
elif [ -d ../rz/fsp/src/bsp/mcu/all/ca ]; then
  if [ -f $secondary_path/secondary_CR52.bin ] && [ -s $secondary_path/secondary_CR52.bin ]; then
    aarch64-none-elf-objcopy -I binary -O elf64-littleaarch64 -B aarch64 --rename-section .data=.secondary,alloc,data,readonly,load,contents $secondary_path/secondary_CR52.bin $secondary_path/secondary_aarch64_CR52.o
  fi
  if [ -f $secondary_path/secondary_noncache_CR52.bin ] && [ -s $secondary_path/secondary_noncache_CR52.bin ]; then
    aarch64-none-elf-objcopy -I binary -O elf64-littleaarch64 -B aarch64 --rename-section .data=.secondary_noncache,alloc,data,readonly,load,contents $secondary_path/secondary_noncache_CR52.bin $secondary_path/secondary_noncache_aarch64_CR52.o
  fi
  if [ -f $secondary_path/secondary_systemram_CR52.bin ] && [ -s $secondary_path/secondary_systemram_CR52.bin ]; then
    aarch64-none-elf-objcopy -I binary -O elf64-littleaarch64 -B aarch64 --rename-section .data=.secondary,alloc,data,readonly,load,contents $secondary_path/secondary_systemram_CR52.bin $secondary_path/secondary_systemram_aarch64_CR52.o
  fi
  if [ -f $secondary_path/secondary_atcm_CR52_0.bin ] && [ -s $secondary_path/secondary_atcm_CR52_0.bin ]; then
    aarch64-none-elf-objcopy -I binary -O elf64-littleaarch64 -B aarch64 --rename-section .data=.secondary_atcm_cr520,alloc,data,readonly,load,contents $secondary_path/secondary_atcm_CR52_0.bin $secondary_path/secondary_atcm_aarch64_CR52_0.o
  fi
  if [ -f $secondary_path/secondary_btcm_CR52_0.bin ] && [ -s $secondary_path/secondary_btcm_CR52_0.bin ]; then
    aarch64-none-elf-objcopy -I binary -O elf64-littleaarch64 -B aarch64 --rename-section .data=.secondary_btcm_cr520,alloc,data,readonly,load,contents $secondary_path/secondary_btcm_CR52_0.bin $secondary_path/secondary_btcm_aarch64_CR52_0.o
  fi
  if [ -f $secondary_path/secondary_atcm_CR52_1.bin ] && [ -s $secondary_path/secondary_atcm_CR52_1.bin ]; then
    aarch64-none-elf-objcopy -I binary -O elf64-littleaarch64 -B aarch64 --rename-section .data=.secondary_atcm_cr521,alloc,data,readonly,load,contents $secondary_path/secondary_atcm_CR52_1.bin $secondary_path/secondary_atcm_aarch64_CR52_1.o
  fi
  if [ -f $secondary_path/secondary_btcm_CR52_1.bin ] && [ -s $secondary_path/secondary_btcm_CR52_1.bin ]; then
    aarch64-none-elf-objcopy -I binary -O elf64-littleaarch64 -B aarch64 --rename-section .data=.secondary_btcm_cr521,alloc,data,readonly,load,contents $secondary_path/secondary_btcm_CR52_1.bin $secondary_path/secondary_btcm_aarch64_CR52_1.o
  fi
fi

echo "Pre build script complete"
