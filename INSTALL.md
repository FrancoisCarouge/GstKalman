# Installation

## Prerequisite

Install a C++26 compiler, [CMake](https://cmake.org) 4.5 or later, [GStreamer](https://gstreamer.freedesktop.org/), and [oneTBB](https://github.com/uxlfoundation/oneTBB). For example, for the last two, on Ubuntu:

```shell
sudo apt install gstreamer1.0-plugins-base gstreamer1.0-tools libgstreamer1.0-dev libtbb-dev
```

## From Repository Sources

Install the plugin on Linux by cloning the repository, configuring, building, and installing the project:

```shell
git clone --depth 1 "https://github.com/FrancoisCarouge/gstkalman"
cmake -S "gstkalman" -B "build" -DCMAKE_BUILD_TYPE="Release"
cmake --build "build" --parallel
sudo cmake --install "build"
```

The `Release` build type optimizes the plugin: without it, each frame takes several times longer to filter.

The plugin is installed in the plugin directory of GStreamer, `/usr/lib/x86_64-linux-gnu/gstreamer-1.0` on Ubuntu for example, where every GStreamer application finds it:

```shell
gst-inspect-1.0 kalman
```

To install it elsewhere, add `--prefix <directory>` to the last command, then set the `GST_PLUGIN_PATH` environment variable to the directory where the plugin is installed, which the command prints.

# Development Build & Run

## Installation Packages

```shell
git clone --depth 1 "https://github.com/FrancoisCarouge/gstkalman"
cmake -S "gstkalman" -B "build" -DCMAKE_BUILD_TYPE="Release"
cmake --build "build" --target "package" --parallel
cmake --build "build" --target "package_source" --parallel
```
