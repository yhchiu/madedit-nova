#!/bin/sh
exec ../configure --with-gtk=3 --enable-aui --enable-ipc --enable-shared --enable-debug "$@"
