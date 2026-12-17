#!/bin/sh
exec ../configure --with-wx-config="${WX_CONFIG:-wx-config}" CXXFLAGS="-O3" "$@"
