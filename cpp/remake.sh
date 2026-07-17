#!/bin/bash

# A script to use for whenever you want to remake your plug-in after changes
# Written for Mac machines, for Unix Makefile Generator
PLUGIN_NAME="tide-delay-plugin"
CURR_DIR=$(pwd)

# Replaces the old CLAP plug-in folder with your new build
cd /Users/user1/Library/Audio/Plug-Ins/CLAP
rm -rf $PLUGIN_NAME.clap

cd $CURR_DIR
cmake --build build --target $PLUGIN_NAME --parallel --config Debug
cp -r build/$PLUGIN_NAME.clap ~/Library/Audio/Plug-Ins/CLAP