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
cmake -S "gstkalman" -B "build"
cmake --build "build" --parallel
sudo cmake --install "build"
```

# Development Build & Run

## Installation Packages

```shell
git clone --depth 1 "https://github.com/FrancoisCarouge/gstkalman"
cmake -S "gstkalman" -B "build"
cmake --build "build" --target "package" --parallel
cmake --build "build" --target "package_source" --parallel
```
