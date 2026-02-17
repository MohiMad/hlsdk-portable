#!/bin/bash
# Force 64-bit build
cmake -D64BIT=ON .. && make -j$(nproc) && ../deploy.sh
