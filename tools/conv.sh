#!/bin/bash
# Compila el conversor para el PC: build/conv/conv.exe (el mismo codigo que lleva el VPK)
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH; mkdir -p build/conv
g++ -std=gnu++20 -O2 -g -Wall -Wno-unused -Imotor -Igenerado tools/conv_pc.cpp motor/conv_*.cpp -o build/conv/conv.exe -static -lvorbisenc -lvorbis -logg
