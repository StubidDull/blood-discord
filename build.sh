#!/bin/sh
# Checks, tests and builds the app. Usage: ./build.sh
set -e
cd "$(dirname "$0")"
export PATH="$HOME/.blood/bin:$PATH"
# Use the graphics library stored in this project (see README.md).
export BLOOD_CC="$PWD/vendor/wgpu-native/bin/wgpu-clang"
blood check
blood test --all-reaching
blood build -o blood_discord
blood build blood_discord.voice_test.main -o blood_discord_voice_test
