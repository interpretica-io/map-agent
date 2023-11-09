#!/bin/bash
set -e
echo "compile warns stage"

pwd

cd src/
make clean
make "CFLAGS+=-I/usr/include/libnl3 -Werror -Wall -DAGENT_ISLAND_PREVENTION \
-DAGENT_DYNAMIC_CNTLR -DAGENT_SYNC_DYNAMIC_CNTLR_CONFIG -DOPER_CHAN_CHANGE_RELAY_MCAST \
-DEASYMESH_VERSION=4 -DUSE_LIBDPP -Wno-error=deprecated-declarations"
make clean
make "CFLAGS+=-I/usr/include/libnl3 -Werror -Wall -DAGENT_ISLAND_PREVENTION \
-DAGENT_DYNAMIC_CNTLR -DAGENT_SYNC_DYNAMIC_CNTLR_CONFIG -DOPER_CHAN_CHANGE_RELAY_MCAST \
-DEASYMESH_VERSION=2 -Wno-error=deprecated-declarations"
