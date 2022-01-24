#!/bin/bash
set -e
echo "compile warns stage"

pwd

cd src/
make "CFLAGS+=-I/usr/include/libnl3 -Werror -Wall"
