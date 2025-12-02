#!/bin/bash
# Compile for x86_64 to match the installed SDL2 library
gcc -arch x86_64 -Wall -std=c99 main.c -o snake $(pkg-config --cflags --libs sdl2)
