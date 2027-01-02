# Changelog

All notable changes to GstKalman are documented here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

No version is released yet. These are the changes since the development of 2022 and 2023, which introduced the `kalman` element.

### Added

- The `q` property of `kalman`, the process uncertainty: the variance of the change of a pixel in one second, 0 by default. Each frame counts for the time elapsed since the last one.
- `kalman` filters the `RGB` and `BGR` formats, each color on its own. `videoconvert` now gives it an RGB video as such, rather than converted to `Y444`: ask for `Y444` between the two to filter the luma only, several times faster.
- `kalman` filters the `RGBA`, `BGRA`, `ARGB`, and `ABGR` formats, the transparency as each color. `videoconvert` now keeps the transparency of a video before `kalman`, rather than convert it to `RGB`.
- `kalman` filters the `RGBx`, `BGRx`, `xRGB`, and `xBGR` formats, common on screens and graphics processors: each color on its own, and the unused byte is left as it is. These videos no longer need a conversion to `RGB`.
- The `rtpdelaytrend` element: it estimates whether the delay of a network grows, an early sign of its congestion, from the transport-wide congestion control feedback of an RTP session. Its `variation` and `jitter` properties give the results, in milliseconds.

### Changed

- The `r` property of `kalman`, the output uncertainty, defaults to 1, up from 0: by default, each pixel is the average of its measurements.
- The `r` property of `kalman` is 1/12 at least, the variance of the rounding of a pixel to a level. `r=0`, which turned the video black, is now refused.
- `kalman` accepts only the formats which it filters properly: `GRAY8`, `I420`, `YV12`, `NV12`, `NV21`, `Y42B`, `Y444`, and the RGB formats above. It accepted every raw format, and damaged the picture of the others: they now need a `videoconvert` before it.
- The GStreamer Kalman Filter Video Plugin is now the GStreamer Kalman Filters Plugin: not all of its elements filter video.
- `gst-inspect-1.0` describes the `kalman` element by what it does, no longer as a plugin.
- Requires C++26, up from C++23, and CMake 4.5, up from 3.24.
- The build always fetches the latest [Kalman](https://github.com/FrancoisCarouge/Kalman), [SparseLinearAlgebra](https://github.com/FrancoisCarouge/SparseLinearAlgebra), [TypedLinearAlgebra](https://github.com/FrancoisCarouge/TypedLinearAlgebra), and [mp-units](https://github.com/mpusz/mp-units), and never uses installed ones.
- The build finds GStreamer by its pkg-config packages: it follows `PKG_CONFIG_PATH`, and stops with a clear error without GStreamer.
- The installation instructions build an optimized plugin, several times faster.
- The plugin is installed in the plugin directory of GStreamer, which finds it without `GST_PLUGIN_PATH`, rather than in `/usr/local/lib`.

### Removed

- The ScopeGuard and Trompeloeil dependencies.
- The CMake package and the headers of Kalman, installed with the plugin: GStreamer loads the plugin when it runs, and no project links to it.

### Fixed

- Without any property, `kalman` no longer outputs a black video.
- The `p` property of `kalman` starts at its default of 1, rather than 0.
- The `p` and `r` properties of `kalman` read back their value, rather than 0.
- The memory of the filters is freed with the element.
- `kalman` fails on a buffer smaller than its frame, rather than read and write past its end.
- `kalman` stopped, then played again, starts new filters, rather than continue those of the previous stream.
- `kalman` starts new filters after a flushing seek, and when another stream follows without a stop, as with `concat`, rather than mix the frames before and after.
- `kalman` starts new filters when a video is rotated, from 640x360 to 360x640 for example, rather than mix the pixels of the two pictures.
- `kalman` rounds each pixel to the nearest level, rather than drop the fraction of its estimate: a noisy video no longer comes out darker, by half a level on average.
- `kalman` filters the whole picture when its width is not a multiple of four, as that of a 1918x1080 video: it took the padding of the rows for pixels, and left out the end of the picture.
- `kalman` counts the pixels of the frames larger than 46340x46340, rather than overflow.
- An application can set and read the properties of `kalman` from another thread while the stream runs, without a data race.
- `kalman` created with a value out of the range of a property, such as `r=-1` in a `gst-launch-1.0` pipeline, keeps its default, rather than 0.
