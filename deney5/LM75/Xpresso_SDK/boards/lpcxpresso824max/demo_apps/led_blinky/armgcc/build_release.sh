#!/bin/sh
if [ -d "CMakeFiles" ];then rm -rf CMakeFiles; fi
if [ -f "Makefile" ];then rm -f Makefile; fi
if [ -f "cmake_install.cmake" ];then rm -f cmake_install.cmake; fi
if [ -f "CMakeCache.txt" ];then rm -f CMakeCache.txt; fi
#AO!: Added to make cmake happy:
export ARMGCC_DIR=/home/onat/elektronik/ARM/Compiler/gcc-arm-none-eabi-4_9-2015q2/
export CMAKE_MAKE_PROGRAM=make
export CMAKE_ASM_COMPILER=arm-none-eabi-gcc
cmake -DCMAKE_TOOLCHAIN_FILE="../../../../../tools/cmake_toolchain_files/armgcc.cmake" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=release  .
make -j 2>&1 | tee build_log.txt
