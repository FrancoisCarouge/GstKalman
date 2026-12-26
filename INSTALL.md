# Installation

## Prerequisite

Install a C++26 compiler, [CMake](https://cmake.org) 4.5 or later, [GStreamer](https://gstreamer.freedesktop.org/), and [oneTBB](https://github.com/uxlfoundation/oneTBB). For example, for the last two, on Ubuntu:

```shell
sudo apt install gstreamer1.0-plugins-base gstreamer1.0-tools libgstreamer1.0-dev libtbb-dev
```

## From Repository Sources

Install and use the library in your projects by cloning the repository, configuring, and installing the project on all platforms:

```shell
git clone --depth 1 "https://github.com/FrancoisCarouge/gstkalman"
cmake -S "gstkalman" -B "build"
cmake --build "build" --parallel
sudo cmake --install "build"
```

# Development Build & Run

## Installation Packages

### Linux

```shell
git clone --depth 1 "https://github.com/FrancoisCarouge/gstkalman"
cmake -S "gstkalman" -B "build"
cmake --build "build" --target "package" --parallel
cmake --build "build" --target "package_source" --parallel
```

### Windows

```shell
git clone --depth 1 "https://github.com/FrancoisCarouge/gstkalman"
cmake -S "gstkalman" -B "build"
cmake --build "build" --target "package" --parallel --config "Release"
cmake --build "build" --target "package_source" --parallel --config "Release"
```