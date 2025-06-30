#!/bin/bash

# Set up Conan profile
conan profile detect --force
conan profile update settings.arch=aarch64 default
conan profile update settings.arch_build=aarch64 default
conan profile update settings.os_build=Linux default
conan profile update settings.compiler=gcc default
conan profile update settings.compiler.version=14 default
conan profile update settings.compiler.libcxx=libstdc++11 default
conan profile update env.CC=/usr/local/bin/aarch64-none-linux-gnu-gcc default
conan profile update env.CXX=/usr/local/bin/aarch64-none-linux-gnu-g++ default

# Setup a bash ailas
echo "alias fd=fdfind" >> ~/.bashrc
