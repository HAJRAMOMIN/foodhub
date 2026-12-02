#!/bin/sh
# Rebuild foodhub.wasm after you change FoodHub.cpp
# Needs Python 3:  pip install ziglang
python3 -m ziglang c++ -target wasm32-wasi -O2 -s -std=c++11 -fno-exceptions \
  -U_LIBCPP_HAS_FILESYSTEM -D_LIBCPP_HAS_FILESYSTEM=1 \
  -o foodhub.wasm FoodHub.cpp wasm_fstream_support.cpp
echo "Built foodhub.wasm"
