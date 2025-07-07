#!/bin/bash

# Set up Conan profile
conan profile detect --force

# Setup a bash ailas
echo "alias fd=fdfind" >> ~/.bashrc
