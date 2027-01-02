# GStreamer Kalman Filters Plugin

GStreamer is a pipeline-based multimedia framework that links together a wide variety of media processing systems to complete complex workflows. The Kalman filter is a Bayesian filter that uses multivariate Gaussians.

This library applies a single precision, no input, constant system dynamic model Kalman filter to the pixels of the frames of a raw video stream with computation performed on CPU with an opportunity for diverse execution parallelisms. It also estimates whether the delay of a network grows, an early sign of its congestion, from the feedback of the receiver of an RTP stream.

See the [documentation](https://francoiscarouge.github.io/GstKalman/index.xhtml) of the latest version.

[![Pipeline](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/pipeline.yml/badge.svg)](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/pipeline.yml)
[![Sanitizer](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/sanitizer.yml/badge.svg)](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/sanitizer.yml)
[![Format](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/format.yml/badge.svg)](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/format.yml)
[![ClangTidy](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/clang_tidy.yml/badge.svg)](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/clang_tidy.yml)
[![CppCheck](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/cppcheck.yml/badge.svg)](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/cppcheck.yml)
[![Doxygen](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/doxygen.yml/badge.svg)](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/doxygen.yml)
[![Valgrind](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/valgrind_memory.yml/badge.svg)](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/valgrind_memory.yml)
[![Public Domain](https://img.shields.io/badge/License-Public%20Domain%20%F0%9F%94%97-brightgreen)](https://raw.githubusercontent.com/francoiscarouge/GstKalman/master/LICENSE.txt)
[![Deploy Unit Test Code Coverage](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/deploy_coverage.yml/badge.svg)](https://francoiscarouge.github.io/GstKalman/unit_test_coverage.xhtml)
[![Deploy Doxygen](https://github.com/FrancoisCarouge/GstKalman/actions/workflows/deploy_doxygen.yml/badge.svg)](https://francoiscarouge.github.io/GstKalman/index.xhtml)
[![Sponsor](https://img.shields.io/badge/Support-Sponsor%20%F0%9F%94%97-brightgreen)](http://paypal.me/francoiscarouge)

The GStreamer inspected plugin information:
```
Plugin Details:
  Name                     kalman
  Description              Kalman filters plugin
  Filename                 build/source/libgstkalman.so
  Version                  0.1.0
  License                  Unlicense
  Source module            kalman
  Binary package           kalman
  Origin URL               https://github.com/FrancoisCarouge/GstKalman

  kalman: Kalman Filter
  rtpdelaytrend: RTP Delay Trend Estimator

  2 features:
  +-- 2 elements
```

The GStreamer inspected information of the `kalman` element:
```
Factory Details:
  Rank                     none (0)
  Long-name                Kalman Filter
  Klass                    Filter/Effect/Video
  Description              Filters the noise of a video, each pixel by its own Kalman filter.
  Author                   Francois Carouge <francois.carouge@gmail.com>

Plugin Details:
  Name                     kalman
  Description              Kalman filters plugin
  Filename                 build/source/libgstkalman.so
  Version                  0.1.0
  License                  Unlicense
  Source module            kalman
  Binary package           kalman
  Origin URL               https://github.com/FrancoisCarouge/GstKalman

GObject
 +----GInitiallyUnowned
       +----GstObject
             +----GstElement
                   +----GstBaseTransform
                         +----GstKalman

Pad Templates:
  SINK template: 'sink'
    Availability: Always
    Capabilities:
      video/x-raw
                 format: { (string)GRAY8, (string)I420, (string)YV12, (string)NV12, (string)NV21, (string)Y42B, (string)Y444, (string)RGB, (string)BGR, (string)RGBA, (string)BGRA, (string)ARGB, (string)ABGR, (string)RGBx, (string)BGRx, (string)xRGB, (string)xBGR }

  SRC template: 'src'
    Availability: Always
    Capabilities:
      video/x-raw
                 format: { (string)GRAY8, (string)I420, (string)YV12, (string)NV12, (string)NV21, (string)Y42B, (string)Y444, (string)RGB, (string)BGR, (string)RGBA, (string)BGRA, (string)ARGB, (string)ABGR, (string)RGBx, (string)BGRx, (string)xRGB, (string)xBGR }

Element has no clocking capabilities.
Element has no URI handling capabilities.

Pads:
  SINK: 'sink'
    Pad Template: 'sink'
  SRC: 'src'
    Pad Template: 'src'

Element Properties:

  name                : The name of the object
                        flags: readable, writable
                        String. Default: "kalman0"

  p                   : Initialize estimate uncertainty.
                        flags: readable, writable
                        Float. Range:               0 -    3.402823e+38 Default:               1

  parent              : The parent of the object
                        flags: readable, writable
                        Object of type "GstObject"

  q                   : Initialize process uncertainty: the variance of the change of a pixel in one second.
                        flags: readable, writable
                        Float. Range:               0 -    3.402823e+38 Default:               0

  qos                 : Handle Quality-of-Service events
                        flags: readable, writable
                        Boolean. Default: false

  r                   : Initialize output uncertainty: the variance of the noise of a pixel, at least that of its rounding to a level, 1/12.
                        flags: readable, writable
                        Float. Range:      0.08333334 -    3.402823e+38 Default:               1
```

The GStreamer inspected information of the `rtpdelaytrend` element:
```
Factory Details:
  Rank                     none (0)
  Long-name                RTP Delay Trend Estimator
  Klass                    Filter/Network/RTP
  Description              Estimates whether the delay of a network grows, an early sign of its congestion, from the feedback of the receiver of an RTP stream.
  Author                   Francois Carouge <francois.carouge@gmail.com>

Plugin Details:
  Name                     kalman
  Description              Kalman filters plugin
  Filename                 build/source/libgstkalman.so
  Version                  0.1.0
  License                  Unlicense
  Source module            kalman
  Binary package           kalman
  Origin URL               https://github.com/FrancoisCarouge/GstKalman

GObject
 +----GInitiallyUnowned
       +----GstObject
             +----GstElement
                   +----GstRtpDelayTrend

Pad Templates:
  SINK template: 'sink'
    Availability: Always
    Capabilities:
      application/x-rtp

  SRC template: 'src'
    Availability: Always
    Capabilities:
      application/x-rtp

Element has no clocking capabilities.
Element has no URI handling capabilities.

Pads:
  SINK: 'sink'
    Pad Template: 'sink'
  SRC: 'src'
    Pad Template: 'src'

Element Properties:

  jitter              : Deviation of the jitter of the network, in ms.
                        flags: readable
                        Double. Range:               0 -   1.797693e+308 Default:               1

  name                : The name of the object
                        flags: readable, writable
                        String. Default: "rtpdelaytrend0"

  p                   : Initialize estimate uncertainty: the variance of the variation at first, in ms^2.
                        flags: readable, writable
                        Double. Range:               0 -   1.797693e+308 Default:             0.1

  parent              : The parent of the object
                        flags: readable, writable
                        Object of type "GstObject"

  q                   : Initialize process uncertainty: the variance of the change of the variation from one group of packets to the next, in ms^2.
                        flags: readable, writable
                        Double. Range:               0 -   1.797693e+308 Default:           0.001

  r                   : Initialize output uncertainty: the variance of the jitter until the filter learns it, in ms^2.
                        flags: readable, writable
                        Double. Range:               0 -   1.797693e+308 Default:               1

  variation           : Estimate of the variation of the delay between two groups of packets, in ms: positive when a queue grows on the path, negative when it empties.
                        flags: readable
                        Double. Range:  -1.797693e+308 -   1.797693e+308 Default:               0
```

# Examples

Once the plugin is [installed](#installation), filter the sample video, from the directory of the installation commands. On Ubuntu, reading this video takes the `gstreamer1.0-plugins-good` and `gstreamer1.0-libav` packages.

```shell
gst-launch-1.0 uridecodebin uri="file://$PWD/gstkalman/sample/data/roundhay_garden.mp4" \
  ! videoconvert ! kalman p=100 r=100 ! autovideosink
```

Estimate the trend of the delay between a sender and a receiver, both on this computer. The receiver returns the arrival times of the packets, as their transport-wide congestion control extension asks. The command prints the estimate, `variation`, and the deviation of the noise, `jitter`, in milliseconds, each time they are updated, until it is interrupted. On Ubuntu, it takes the `gstreamer1.0-plugins-good` package.

```shell
CAPS="application/x-rtp,media=video,clock-rate=90000,encoding-name=RAW,payload=96,rtcp-fb-transport-cc=(boolean)true,extmap-1=http://www.ietf.org/id/draft-holmer-rmcat-transport-wide-cc-extensions-01"
gst-launch-1.0 --verbose rtpbin name=sender rtp-profile=avpf rtpbin name=receiver rtp-profile=avpf \
  videotestsrc is-live=true ! video/x-raw,width=160,height=120 ! rtpvrawpay ! "$CAPS" \
  ! rtpdelaytrend ! sender.send_rtp_sink_0 \
  sender.send_rtp_src_0 ! udpsink host=127.0.0.1 port=5000 async=false \
  udpsrc port=5000 caps="$CAPS" ! receiver.recv_rtp_sink_0 \
  receiver. ! application/x-rtp ! fakesink async=false \
  receiver.send_rtcp_src_0 ! udpsink host=127.0.0.1 port=5001 sync=false async=false \
  udpsrc port=5001 caps=application/x-rtcp ! sender.recv_rtcp_sink_0 \
  | grep --line-buffered --extended-regexp "variation = |jitter = "
```

An application reads these properties, or connects to their `notify` signals, to lower its bitrate when the variation stays positive, before the network loses packets.

# Installation

```shell
git clone --depth 1 "https://github.com/FrancoisCarouge/gstkalman"
cmake -S "gstkalman" -B "build" -DCMAKE_BUILD_TYPE="Release"
cmake --build "build" --parallel
sudo cmake --install "build"
```

[For more, see installation instructions](INSTALL.md).

# Resources

## Third Party Acknowledgement

The library is designed, developed, and tested with the help of third-party tools and services acknowledged and thanked here:

- [actionlint](https://github.com/rhysd/actionlint) for GitHub Actions workflow linting.
- [actions-gh-pages](https://github.com/peaceiris/actions-gh-pages) to upload the documentation to GitHub pages.
- [check-jsonschema](https://github.com/python-jsonschema/check-jsonschema) for workflow, Dependabot, and citation file schema validation.
- [Clang](https://clang.llvm.org) for compilation and code sanitizers.
- [clang-format](https://clang.llvm.org/docs/ClangFormat.html) for code formatting.
- [clang-tidy](https://clang.llvm.org/extra/clang-tidy/) for static analysis.
- [CMake](https://cmake.org) for build automation.
- [cmakefmt](https://cmakefmt.dev) for pretty CMake list files.
- [CodeQL](https://codeql.github.com) for code scanning.
- [codespell](https://github.com/codespell-project/codespell) for spell checking.
- [cppcheck](https://cppcheck.sourceforge.io) for static analysis.
- [Doxygen](https://doxygen.nl) for documentation generation.
- [Doxygen Awesome](https://github.com/jothepro/doxygen-awesome-css) for pretty documentation.
- [GCC](https://gcc.gnu.org) for compilation and code sanitizers.
- [gitleaks](https://github.com/gitleaks/gitleaks) for secret scanning.
- [GStreamer](https://gstreamer.freedesktop.org) for the multimedia framework.
- [Kalman](https://github.com/FrancoisCarouge/Kalman) for the Kalman filter.
- [lcov](http://ltp.sourceforge.net/coverage/lcov.php) to process coverage information.
- [mp-units](https://github.com/mpusz/mp-units) for the quantities and units library.
- [oneTBB](https://github.com/uxlfoundation/oneTBB) for parallel execution.
- [OpenSSF Scorecard](https://github.com/ossf/scorecard) for supply-chain security assessment.
- [pre-commit](https://pre-commit.com) for repository hygiene hooks.
- [SparseLinearAlgebra](https://github.com/FrancoisCarouge/SparseLinearAlgebra) for the compile-time sparsity patterns.
- [TypedLinearAlgebra](https://github.com/FrancoisCarouge/TypedLinearAlgebra) for the typed matrices.
- [Valgrind](https://valgrind.org) to check for correct memory management.

## Contributors

Thank you to everyone who has contributed code, tests, or documentation!

- [François Carouge](https://github.com/FrancoisCarouge) — creator and maintainer.

See [CONTRIBUTORS.md](https://github.com/FrancoisCarouge/GstKalman/blob/master/CONTRIBUTORS.md) for the full, credited list, [CHANGELOG.md](https://github.com/FrancoisCarouge/GstKalman/blob/master/CHANGELOG.md) for notable changes, and [CONTRIBUTING.md](https://github.com/FrancoisCarouge/GstKalman/blob/master/CONTRIBUTING.md) to join.

## Sponsors

Become a sponsor today! Support this project with coffee and infrastructure!

[![Sponsor](https://img.shields.io/badge/Support-Sponsor-brightgreen)](http://paypal.me/francoiscarouge)

### Corporations & Institutions

*Your group logo and link here!*

### Individuals

*Your name and link here!*

Thanks everyone!

# License

<img align="right" width="100" src="https://opensource.org/wp-content/uploads/2006/09/OSIApproved.png" alt="Open Source Initiative Approved License">

GStreamer Kalman Filters Plugin is public domain:

This is free and unencumbered software released into the public domain.

Anyone is free to copy, modify, publish, use, compile, sell, or
distribute this software, either in source code form or as a compiled
binary, for any purpose, commercial or non-commercial, and by any
means.

In jurisdictions that recognize copyright laws, the author or authors
of this software dedicate any and all copyright interest in the
software to the public domain. We make this dedication for the benefit
of the public at large and to the detriment of our heirs and
successors. We intend this dedication to be an overt act of
relinquishment in perpetuity of all present and future rights to this
software under copyright law.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
OTHER DEALINGS IN THE SOFTWARE.

For more information, please refer to <https://unlicense.org>
