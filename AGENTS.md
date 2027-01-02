# AGENTS.md

Guidance for coding agents working in this repository (the GStreamer Kalman filters plugin, `git@github.com:FrancoisCarouge/GstKalman.git`). This file is the repository root; all paths below are relative to it.

Human contributors: see [CONTRIBUTING.md](CONTRIBUTING.md). AI coding agents: this file.

## AI agent conduct

- **You are the author.** Understand and be able to defend every line, however much a model wrote. A change nobody can explain is not ready.
- **This is bleeding-edge C++26 inside a C object system.** Models are weakest exactly here — watch for confident-but-wrong template metaprogramming on the filter side, and for C++ assumptions that GObject does not honor on the element side (see "GObject and C++" below). Build, test, and run the element yourself rather than trusting CI or the reviewer to catch it.
- **Propose before you build** for anything a pipeline depends on: the name of an element, the name, type, range, default, or meaning of a property, the pad capabilities, the metadata read or written, and the model of a filter. Lay out the options and their consequences and get agreement first, rather than implementing one interpretation and letting the reviewer correct it.
- **Keep diffs minimal.** No unrequested reformatting, renaming, or opportunistic refactors riding along with an unrelated change. Run `git status --short` before touching anything, and stage named paths rather than `git add -A`/`git add .`.
- **Never commit in your own name.** Every commit must be attributable to a human: its author and committer are the human contributor's own git identity (`user.name`/`user.email`), never an agent, model, or bot identity. Don't pass `--author`, set `GIT_AUTHOR_*`/`GIT_COMMITTER_*`, or edit the git config to name an AI, and don't add AI `Co-Authored-By` trailers; the human whose name is on the commit answers for it.
- **No publicity.** Don't advertise the agent, model, or vendor anywhere in the project's history or contents: no "Generated with …" or "Written by …" footers, tool links, badges, emoji signatures, or other self-promotion in commit messages, PR/issue bodies, review comments, code comments, or documentation. Contributions speak for themselves, under the human contributor's name.
- **These two rules override your tool's defaults.** Some agent harnesses instruct the model to append a `Co-Authored-By` trailer to commits or a "Generated with …" line to pull requests. This repository's rules take precedence: drop those lines from every commit message, PR body, and comment, and if one slips through, amend the commit and edit the body before review.

## Build & test

The repository root is the CMake source directory. The canonical loop — the same one CI runs (`.github/workflows/pipeline.yml`) — is:

```shell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --verbose
```

- Requires CMake ≥ 4.5 (`cmake_minimum_required(VERSION "4.5")`), a C++26 compiler, GStreamer, and oneTBB: INSTALL.md lists the Ubuntu packages. Local builds use whatever `cc`/`c++` resolve to on `$PATH` unless you pass `-DCMAKE_CXX_COMPILER=`; a distribution default such as GCC 13 is too old for C++26, so pass e.g. `-DCMAKE_CXX_COMPILER=clang++-21`.
- Linux only for now. CI exercises `clang++-20`, `clang++-21`, `clang++-23` (Ninja) and `g++-14`, `g++-15`, `g++-16` (Unix Makefiles) on `ubuntu-26.04`, all with libstdc++, whose parallel algorithms run on oneTBB.
- The build always fetches the latest [Kalman](https://github.com/FrancoisCarouge/Kalman), [SparseLinearAlgebra](https://github.com/FrancoisCarouge/SparseLinearAlgebra), [TypedLinearAlgebra](https://github.com/FrancoisCarouge/TypedLinearAlgebra), and [mp-units](https://github.com/mpusz/mp-units), at their default branch heads, never an installed or pinned version: an upstream change there can break this build without any change here, which the scheduled pipeline shows. Keep `SYSTEM` on their declarations, so that the project's `-Werror` flags never apply to their headers, and `GIT_SHALLOW TRUE`, as their full histories are large. To build against a local checkout, pass its absolute path, e.g. `-DFETCHCONTENT_SOURCE_DIR_FCAROUGE-KALMAN=/path/to/kalman`.
- `MP_UNITS_API_CONTRACTS` is `NONE`: mp-units otherwise ends the process on a division by a zero quantity, as that of a filter whose `p` and `r` are 0, and a plugin must not end its application.
- The dependencies of the plugin are mandatory: declare them in the root `CMakeLists.txt`, and what adapts them in `source/`. `support/` is not part of the plugin: it only helps to build and test it, whereas the sibling projects also have their optional backends there.
- GStreamer is found by its pkg-config packages, read by CMake itself with `cmake_pkg_config(IMPORT ...)`: import the package of each of its libraries that a target uses, and link `PkgConfig::<package>`, which brings GLib and GObject. CMake asks the `pkg-config` program only for the directories to search, in addition to `PKG_CONFIG_PATH`. Do not use `pkg_check_modules()`: it finds GStreamer without its include directories where the `libunwind-dev` package of LLVM, a dependency of its `libc++-dev`, replaces that of the distribution.
- The plugin is installed in the plugin directory of GStreamer, the `pluginsdir` variable of its pkg-config package, relative to the installation prefix, whose default is that of GStreamer: `/usr` on Ubuntu, so pass `--prefix` to try an installation. Nothing else is installed: keep `EXCLUDE_FROM_ALL` on the declaration of each dependency, or its headers are too.
- The options of `support/CMakeLists.txt` undefine `NDEBUG` (`-UNDEBUG`), so the assertions of the tests and of the sample, and the calls they contain, hold in every configuration.
- The pipeline builds what the users install, with the `Release` build type. Without one, nothing is optimized, and each frame takes several times longer: never measure nor install such a build. The sanitizers, the coverage, and Valgrind set no build type, as `Release` would replace the `-O0` of their own flags.
- To run a single test, use CTest's `-R`/`--tests-regex`, e.g. `ctest --test-dir build -R gstkalman_kf_1x1x0_pixel_average_pass --output-on-failure`.
- To run the plugin from the build tree, point GStreamer at it, with a registry of its own rather than the user's: `GST_PLUGIN_PATH=build/source GST_REGISTRY=build/registry.bin gst-launch-1.0 videotestsrc num-buffers=10 ! video/x-raw,format=GRAY8 ! kalman p=100 r=100 ! fakesink`. `gst-inspect-1.0 kalman`, with the same variables, prints the element's properties and capabilities, and `GST_DEBUG=3` the warnings of the framework. Prefer `fakesink` or `filesink` to `autovideosink`, which opens a window.
- A pipeline that runs proves neither the values nor the memory. Check the values in a test: with `p` equal to `r`, the output is the running mean of the frames, within the conversion to 8 bits. Check the memory and the undefined behavior with the sanitizers and Valgrind, below.
- Formatting (enforced by `.github/workflows/format.yml`): `clang-format-22 -i -style=file` on every touched `.hpp`/`.cpp`, and [cmakefmt](https://cmakefmt.dev) (`cmakefmt --in-place <file>`; `pipx install cmakefmt`, upgrade with `pipx upgrade cmakefmt`) on every touched `CMakeLists.txt`/`*.cmake`. There is **no `.clang-format` file** in the repo, so `-style=file` falls back to clang-format's built-in LLVM style (80 columns, 2-space indent); use that exact version, other versions disagree on wrapping.
- `cmakefmt` reads the repository-root `.cmakefmt.yaml`: 80 columns and 2-space indent (its defaults), `command_case: unchanged` so mixed-case module commands such as `FetchContent_Declare` keep their spelling, and a `commands:` section describing the project's own functions, `pass`. Declare any new project-level CMake function there too; `cmakefmt --list-unknown-commands .` must report none. Recursive discovery honours `.gitignore`, so `build/` is skipped. CI installs its latest release on every run: keep your local install current.
- Pre-commit hooks (`.pre-commit-config.yaml`, run in CI by `.github/workflows/pre_commit.yml`): `pre-commit install` once per clone installs both the `pre-commit` and `commit-msg` hook types; `pre-commit run -a` runs everything. Covers repository hygiene (LF line endings, whitespace, case/Windows-name conflicts, large files, merge markers), gitleaks, `clang-format` pinned to v22 and `cmakefmt` (the same checks as `format.yml`), codespell, workflow/Dependabot/`CITATION.cff` schema validation, actionlint (`.github/actionlint.yaml` declares the `ubuntu-26.04` runner label), and local checks for the SPDX Unlicense header, `NOLINT`, and the `[tag] description` commit-message form.
- Linting (`.github/workflows/clang_tidy.yml`): `.clang-tidy` enables every check (`*`), minus the listed ones, with warnings as errors. CI uses clang-tidy 23 on `sample/`, `source/`, `support/`, and `test/`. Run it before finishing: `run-clang-tidy-23 -p build path/to/file.cpp`, or version 21, from a `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` build. With the Ninja generator, build first.
  - The headers of GLib and GStreamer are included as `SYSTEM`, so that neither the compiler nor `clang-tidy` reports what their macros expand to, such as the casts of `G_OBJECT(object)`: keep it on any library added, rather than exclude a check. The arguments given to a macro are still checked.
  - The exclusions are those shared by the sibling projects, plus two: `clang-analyzer-optin.core.EnumCastOutOfRange` rejects the combined flags of C enumerations, such as `GST_MAP_READWRITE`, and `llvm-prefer-static-over-anonymous-namespace` contradicts `misc-use-anonymous-namespace`.
  - `misc-include-cleaner`: every standard library symbol needs a direct include of its own header, even if transitively available. The headers of GLib and GStreamer are ignored: include `glib-object.h`, `gst/gst.h`, and the header of each additional library, as their documentation asks.
  - `cppcoreguidelines-pro-type-vararg` rejects the variadic functions of GStreamer, which do not check the types of their arguments: set a property by `gst_util_set_object_arg`, and link elements two by two by `gst_element_link`.
- CppCheck (`.github/workflows/cppcheck.yml`), built from its latest sources, analyzes the repository with every check enabled, and any finding fails. Its suppressions cover its false findings, each limited to one check and one file: fix the code rather than add one. Locally, run the command of the workflow from the repository root.
  - It does not know the macros of GStreamer: define in its command one that it reports as unknown. Its command does not include the headers of GStreamer, as it reports hundreds of casts in them.
- Coverage (`.github/workflows/coverage.yml`, GCC and lcov): the tests must run every line and every function of `source/`, or the check fails and names those they miss. Cover new code with a test, not an exclusion marker. Locally, configure with the `CXXFLAGS` environment variable of the workflow, run the tests, then its `lcov` commands.
  - `-fprofile-update=atomic` keeps the counts exact: the filters run on several threads.
  - `.github/workflows/coverage_comment.yml` comments the result on the pull request. GitHub runs it from `master`, not from the pull request, as it needs the permission to write: a change to it has an effect once merged only.
  - `.github/workflows/deploy_coverage.yml` publishes the report of `master` on the [site](https://francoiscarouge.github.io/GstKalman/unit_test_coverage.xhtml), after each deployment of the documentation, which replaces the whole site. It also runs from `master` only, and repeats the build and `lcov` commands of `coverage.yml`: change both.
  - Two functions of one macro share a line: that line is covered by either, so read the functions as well as the lines.
- Sanitizers (`.github/workflows/sanitizer.yml`): address, integer, leak, thread, type, and undefined, each on the tests declared by `pass()`, any report failing the test. Locally, configure with the flags of the workflow, e.g. `CXXFLAGS='-fsanitize=address -O0 -g' cmake -S . -B build-address -DCMAKE_CXX_COMPILER=clang++-23`, then run `ctest --test-dir build-address --tests-regex '_pass$'`.
  - The executable must be sanitized as the plugin is, and load it in its own process, `GST_REGISTRY_FORK=no`, which `pass()` sets: GStreamer otherwise loads the plugin in a helper process without the sanitizer, and drops it. `gst-launch-1.0`, and so `gstkalman_test_pipeline`, cannot load a sanitized plugin.
  - The address sanitizer runs without `verbosity=1`, unlike the others: its leak check, at the exit of a test, suspends the threads then prints a message, and waits forever for the lock of a thread suspended while it prints its own, such as one of oneTBB which starts.
  - `support/sanitizer/ignorelist.txt` ignores the headers of the system for the integer and type sanitizers, and those of SparseLinearAlgebra for the type one, which reports valid code there. Never add a file of the project to it.
  - The thread sanitizer does not see the synchronization of a library which is not built with it, and reports what it guards. `_GLIBCXX_USE_TBB_PAR_BACKEND=0`, in its flags, makes the parallel algorithms of the standard library serial, without oneTBB. `support/sanitizer/glib.cpp`, built in the tests for this sanitizer only, tells it of the mutex of GLib, and so of the object's lock. It knows nothing of the other means of GLib, its conditions for example, nor the lock of the notifications of an object: two threads of a test must not notify of the properties of one element, which setting a property does. Unset `DEBUGINFOD_URLS` locally: a report otherwise waits for the symbols of the system to download.
  - The others of the sibling projects do not apply to a plugin of a C framework: the memory sanitizer and the control flow integrity need GLib and GStreamer built with them; the real-time sanitizer needs a function declared as such, and the element allocates memory.
- Valgrind (`.github/workflows/valgrind_memory.yml`) runs the same tests, any error or leak failing the test. It also finds the uses of uninitialized memory, which the memory sanitizer cannot find here. Locally, configure with the `COMMAND` and `CXXFLAGS` environment variables of the workflow, then run `ctest --test-dir build --tests-regex '_pass$'`.
  - `_GLIBCXX_USE_TBB_PAR_BACKEND=0` makes the parallel algorithms of the standard library serial: oneTBB otherwise keeps pointers to the filters, which hide their leak, and its threads are reported as lost.
  - `gst-launch-1.0` leaks memory by itself: `gstkalman_test_pipeline` does not run under Valgrind.
- CodeQL (`.github/workflows/codeql.yml`) analyzes the files that its job compiles for vulnerabilities, such as a use after free. The job succeeds even so: it is GitHub's own `CodeQL` check of the pull request which fails on a new alert of a high severity, and shows it on its line.
- Dependency Review (`.github/workflows/dependency_review.yml`) rejects a pull request that adds a dependency with a known vulnerability. It knows the actions of the workflows only, not what `FetchContent` fetches nor the packages of the system.
- Gitleaks (`.github/workflows/gitleaks.yml`) searches for secrets in the commits of a pull request and, on schedule, in the whole history. The pre-commit hook searches the staged changes only. Revoke a secret once pushed: removing it does not remove it from the history.
- OpenSSF Scorecard (`.github/workflows/openssf_scorecard.yml`) rates the practices of the repository, on `master` only, and publishes the result. It refuses to publish that of a job with a `run` step or an action that it does not approve: leave the job as it is.
- Doxygen (`.github/workflows/doxygen.yml`) generates the documentation, any warning failing the check, and `.github/workflows/deploy_doxygen.yml` publishes that of `master` on the [site](https://francoiscarouge.github.io/GstKalman/). Locally, run `doxygen Doxyfile` from `documentation/`, with the version that the action of the workflow installs, then open `documentation/html/index.xhtml`.
  - Doxygen 1.18 warns that it finds no matching member for a function which is declared, then defined with a detailed description and a trailing return type: describe it by a `@brief` alone, or on its declaration.
  - `@cite` cites a publication, rendered by BibTeX, which the workflows install: locally, the `texlive-base` package. A publication cited by one filter has its entry in the `.bib` file of the filter, beside its code; one cited by several, in `documentation/references.bib`. A citation key is unique across the files. Doxygen takes no wildcard: list a new `.bib` file in `CITE_BIB_FILES` of `documentation/Doxyfile`. The bibliography omits links: a `@see` keeps that of the publication, as `@see @cite <key>, <link>`.
- CI runs the pipeline and the checks above only. The other checks of the sibling projects are not set up here yet: write code that meets them, run what you can locally, and describe a check here in the pull request that adds it.

## Architecture

### Scope

The plugin offers Kalman filters as GStreamer elements, and only the filters. What surrounds a filter in a complete product belongs to other elements of the pipeline: decoding, detection, the association of detections to tracks, visual tracking, rendering, or bitrate control. An element reads and writes standard GStreamer buffers, metadata, and events, rather than those of one vendor.

### Plugin and element

`source/plugin.cpp` holds the plugin: its metadata, and its entry point, `initialize`, which registers each element.

`source/kf_1x1x0_pixel/kf_1x1x0_pixel.cpp` holds the element `kalman`, whose filter is in `source/kf_1x1x0_pixel/kf_1x1x0_pixel.hpp`. The element is a `GstBaseTransform` working in place: it runs one Kalman filter per pixel of a raw video, or per color and transparency of each pixel, initialized by the first frame, then predicted and updated by each following one, until the resolution or the format changes, or the stream stops, is flushed by a seek, or is followed by another. Its properties `p`, `q`, and `r` are the initial estimate uncertainty, the process uncertainty of one second, and the output uncertainty. The range of `r` excludes zero, for which the gain of a filter certain of its estimate is 0/0: it starts at 1/12, the variance of the rounding of a value to a level. Each prediction scales the process uncertainty by the time elapsed since the last frame, from their timestamps, or else from the frame rate.

`source/kf_1x1x0_packet_delay_variation/kf_1x1x0_packet_delay_variation.cpp` holds the element `rtpdelaytrend`, whose filter is in `source/kf_1x1x0_packet_delay_variation/kf_1x1x0_packet_delay_variation.hpp`. It stands between the payloader and the session of the sender of an RTP stream, and lets everything through. Its filter runs on the `RTPTWCCPackets` events that the session sends upstream, with the departure and arrival times of the packets: the element groups the packets, then filters the variation of the delay between two groups. Its properties `p`, `q`, and `r` are variances in ms^2, `q` by group of packets, not by second, and `variation` and `jitter` are its results, in ms, of which it notifies the application. It is a plain `GstElement`, as a `GstBaseTransform` would split the lists of packets that the payloaders send.

Beside the code of an element, in the folder of its filter, are the images which help a user understand it. The documentation of its structure, in its source file, shows them; the README does not:

- `<filter>_layout.svg` is its situational diagram: where it stands in a pipeline, drawn as GStreamer does, what its filter measures, Z, and estimates, X. Write it by hand, 720 pixels wide, in the style of the others.
- `<filter>.svg` plots what its filter measures and estimates over time, and what its properties change. It is apart from the diagram. The values it shows are those that the element computes.
- `<filter>_pipeline.svg` is the graph that GStreamer draws of a short pipeline. Generate it again when the pads or the properties of the element change, here from the build tree:

  ```shell
  rm --force build/*.dot
  GST_DEBUG_DUMP_DOT_DIR=build GST_PLUGIN_PATH=build/source GST_REGISTRY=build/registry.bin \
    gst-launch-1.0 videotestsrc num-buffers=1000 ! kalman p=100 r=100 ! fakesink enable-last-sample=false
  dot -Tsvg build/*PAUSED_PLAYING.dot | sed 's/"Bitstream Vera Sans"\|"sans"/"sans-serif"/' > source/kf_1x1x0_pixel/kf_1x1x0_pixel_pipeline.svg
  ```

  The documentation of each structure gives its pipeline, whose sink has the same property here.

The code follows these rules:

- `gst_kalman_get_type` registers the type of the element by `g_type_register_static_simple`, rather than by the macros `G_DECLARE_FINAL_TYPE` and `G_DEFINE_TYPE`, which impose the names of the functions and a structure name reserved by C++, `_GstKalman`. The registration names the functions which initialize the class and the instance. The type's name, `GstKalman`, is the one GStreamer shows.
- GStreamer deduces the name of the plugin's entry point from the file name: `libgstkalman.so` must define the plugin `kalman`. Renaming the library's `OUTPUT_NAME`, or the plugin in `GST_PLUGIN_DEFINE`, alone makes the plugin fail to load. An element's name is independent of both.
- An element is named after what it does for its user, not after its filter, as those of GStreamer are: in lowercase letters and digits, without a separator, after the prefix of its domain if it has one, as in `rtpdelaytrend`. An element which measures a stream takes the name of what it measures, as `level` and `spectrum` do. Its structure and its functions spell the words, `GstRtpDelayTrend` and `gst_rtp_delay_trend_`.
- `capabilities` lists the formats the element accepts: those which start by the luma of the picture, on its own, of one byte per pixel, and those of three colors per pixel, of one byte each, alone, with its transparency, or with an unused byte, `x`. The element filters the luma, and leaves the chroma unchanged, or filters each color and the transparency on their own, for three or four times the memory and about four or five times the time. It leaves the unused byte as it is, without a filter: the loop on the three other bytes has a constant length, as a variable one takes 15 to 25% more time. Add a format there only once the element filters it properly: a pipeline converts the others, by `videoconvert`, or stops with an error.

### GObject and C++

GObject allocates an instance as zeroed memory and calls neither its constructor nor its destructor: a default member initializer never runs, and a member that owns memory leaks. An element with C++ members constructs them in its instance initialization, `gst_<element>_init`, and destroys them in its `finalize`, which then calls the parent class's. The instance initialization also sets each property to its default value, the constant which its specification gives, such as `default_p`. Do not leave it to the `G_PARAM_CONSTRUCT` flag: an element created with a value out of its range, as by `gst-launch-1.0`, would keep the zero of its memory.

- Own a C resource by a smart pointer of the standard library from the statement that acquires it. The functions of GStreamer document whether they transfer the ownership of what they return, or take that of their argument.
- No exception may leave a function called by GStreamer. Report a failure by the function's own result, `GST_FLOW_ERROR` for example.
- `g_return_val_if_fail` checks a precondition, and is removed by `G_DISABLE_CHECKS`: never give it an expression with an effect, nor use it for a failure expected at run time.
- The streaming thread transforms the buffers while the application sets the properties from another one: a property which can change while playing needs the object's lock.

### Filters

The filters are those of [Kalman](https://github.com/FrancoisCarouge/Kalman), declared by its named arguments. They are strongly typed: their states, outputs, and uncertainties are quantities of [mp-units](https://github.com/mpusz/mp-units). Those of several states or outputs hold them in matrices, indexed by [TypedLinearAlgebra](https://github.com/FrancoisCarouge/TypedLinearAlgebra), and stored in the sparsity patterns of [SparseLinearAlgebra](https://github.com/FrancoisCarouge/SparseLinearAlgebra). A position, a size, a velocity, a duration, and a pixel intensity are different types: mixing them must not compile.

- Each filter has its folder, `source/<filter>/`, whose files carry its name, that of its sample in Kalman if it has one: `kf_<states>x<outputs>x<inputs>_<subject>`. Keep it apart from its element, in a header without GStreamer, `source/<filter>/<filter>.hpp`, in the `fcarouge` namespace, under names which tell their subject, `intensity` rather than `value`, so that it is tested on its own, in `test/<filter>/`. The functions which are not templates are implemented in the source file, not in the header. The `gstkalman_<filter>` target provides the filter to the tests. Convert at the boundary: from the buffer or metadata to a quantity on the way in, and back on the way out.
- Implement a model from its paper or specification, cited by `@see`, never from the source of another project whose license is not the Unlicense.
- Kalman does not install the linear algebra facades of its `support/` directory: those of its `mp_units_sparse` backend are copied in `source/fcarouge/`. Keep them synchronized, and unchanged but for the SPDX header. Link `gstkalman_linalg` and include `fcarouge/linalg.hpp`.
- A filter of one state and one output needs no linear algebra: declare it with quantities alone, and include `fcarouge/kalman_mp_units.hpp` instead.
- `source/kf_1x1x0_packet_delay_variation/` holds the filter of the variation of the delay of packets. Kalman has a sample of it: keep the two aligned, their names, comments, documentation, and plots included. The three plots are of the `.json` file, that of the sample, what the filter measures and estimates for each group of packets: draw them again by `gnuplot source/kf_1x1x0_packet_delay_variation/kf_1x1x0_packet_delay_variation.plt`, which needs `jq`.

### Tests

`test/<filter>/<name>.cpp` tests a filter and its element, and `test/plugin/<name>.cpp` the plugin itself, declared by a `pass("<name>")` line of the directory's `CMakeLists.txt` in alphabetical order, and named `gstkalman_<filter>_<name>_pass` in CTest. The function is in `support/support.cmake`. A file holds one test: a static initialization whose verifications are assertions, or static assertions, preceded by the `//! @test` description. It needs neither a display, a network, nor a file outside the repository.

- `GstHarness` runs the element without a pipeline: the test sets the capabilities, pushes a buffer, pulls the result, and compares it to the expected frame. Choose values which the filter computes exactly, so that the comparison is exact too.
- Rows of raw video are padded to a multiple of four bytes: a frame of a width that is not one needs its padding.
- The plugin under test is the only one found, with a registry for each test: the tests run in parallel, whatever the computer has installed. The elements of other plugins, `videotestsrc` for example, are therefore not available.
- `test/kf_1x1x0_packet_delay_variation/feedback.hpp` sends the feedback of a receiver to the element, in the format of the session, without a network.
- `gstkalman_test_pipeline`, in `test/CMakeLists.txt`, runs `kalman` on a generated video with `gst-launch-1.0`: it verifies that the plugin loads, negotiates, and runs in a pipeline, not what it computes.
- `test/linalg/` tests the facades of `source/fcarouge/` with a filter of its own, without GStreamer, against values computed by hand. A filter is `constexpr`: unless a value is read at run time, the compiler runs such a test itself, and leaves nothing to the sanitizers nor to the coverage.
- `test/install/` installs the project in the build tree, then verifies that the plugin is the only file installed, and that GStreamer loads it from there. The pipeline workflow installs it on its computer, where GStreamer must find it without any environment variable.

### Other directories

- `sample/` — `application.cpp`, a GStreamer application playing the video given as its argument, a path or a URI, through the element. It is built, not run as a test: it opens a window.
- `support/` — the compile options of every target, `support.cmake`, the function declaring a test, `main/`, the empty `main` of the tests, and `sanitizer/`, the ignore list of the sanitizers.
- `documentation/` — Doxygen configuration and theme.

### Relation to Kalman, TypedLinearAlgebra, and SparseLinearAlgebra

The project depends on the three, never the reverse, and shares their conventions, tooling, and layout. When a convention changes in one of them, synchronize the others. A need of an element that belongs in a library is proposed there, not worked around here.

## Recipe: adding an element

1. **Proposal.** Describe the use case, the element's name, its pads, its properties with their ranges and defaults, the metadata it reads and writes, its filter's model, and what it leaves to other elements; agree on it first (see AI agent conduct).
2. **Model.** Write the filter in its own header, typed and without GStreamer, with its tests: values against a published reference, and the mixes of quantities which must not compile.
3. **Element.** Write it in its own source file, under the name of its filter: verbatim Unlicense SPDX block, the instance's C++ members constructed and destroyed, each property both set and read, and pad templates limited to the formats it supports.
4. **Registration.** Define the function which registers it by `GST_ELEMENT_REGISTER_DEFINE`, at the end of its source file, out of the unnamed namespace, with `GST_RANK_NONE`, so that no pipeline selects it automatically. Declare this function in `source/plugin.cpp`, and call it in `initialize`.
5. **Tests.** Cover the negotiation of each format, a missing timestamp, a gap in the stream, a change of format, and a restart, as well as the computed values.
6. **Documentation.** Describe it on its structure, with its situational diagram, its plot, and the graph of its pipeline (see Plugin and element). Open the page in a browser: Doxygen does not verify the images.
7. **README.** Add the element, its properties, and an example pipeline.
8. **Verify.** Run the loop above with GCC and Clang, `gst-inspect-1.0` on the element, and the tests of the element under the sanitizers and Valgrind.

## Completion checklist

Before declaring any change complete:

- The diff contains only intentional changes; pre-existing or untracked work is untouched, and line endings are LF.
- Touched `.hpp`/`.cpp` pass `clang-format-22 --Werror --dry-run -style=file`; touched `CMakeLists.txt`/`*.cmake` pass `cmakefmt --check`.
- Touched `.cpp` pass `clang-tidy`.
- `pre-commit run -a` passes.
- New behavior has a test; a bug fix has a regression test that fails without the fix when practical.
- A change visible to a user of the elements or of the build has an entry under `[Unreleased]` in `CHANGELOG.md`.
- `README.md` and the relevant `@brief`/`@details`/`@see`/`@todo` Doxygen are updated alongside the code they describe, `gst-inspect-1.0` output included, and so is this file.
- The build, the tests, and `cmake --install build --prefix <directory>` pass with GCC and Clang.

## Conventions

- Every source/CMake file carries the Unlicense SPDX header block — copy it verbatim (version/URL match the root `CMakeLists.txt`) into any new file.
- No `NOLINT`: rework the code instead.
- No comment in a `CMakeLists.txt` to explain a dependency: the reason belongs in the pull request, or here when it is a rule.
- The documentation of an element and its properties is an interface, printed by `gst-inspect-1.0`: state what a property means to a user of the pipeline, in the units it takes.
- Doxygen tags of different kinds are separated by an empty `//!` line, including `@file` or `@name` and the `@brief` that follows, `@brief` and `@details`, and `@tparam` and `@param`. Tags of the same kind that form a list, such as consecutive `@param`, `@tparam`, or `@retval`, have no empty line between them.
- Blank lines separate groups of statements, not individual statements: includes of the same origin; using-declarations and type aliases; constant declarations; the construction of related objects; a run of checks.
- Uniform initialization, also known as brace initialization, is used as much as possible: braces read the same for every kind of initialization, reject narrowing conversions, and are never parsed as a function declaration. A conversion that may narrow or promote is a named `static_cast`. A function call or a named cast is not an initialization and keeps its parentheses.
- An unused function parameter keeps its name in the signature, never commented out as `/*name*/`, and the body discards it with `static_cast<void>(name);` as its first group of statements: the functions called by GObject and GStreamer have many.
- Class members follow the conventional order, as far as the language allows, so that a reader meets the interface before the implementation: the `public` section first, with its nested types, type aliases, and constants, then its constructors, assignment operators, and destructor, then its member functions; the `protected` section next; the `private` section last, with its helper member functions, then its data members. An instance structure of GObject starts with its parent's structure, as the framework requires.
- No one-letter lowercase locals or parameters: mp-units exports single-letter unit symbols (`m`, `s`, ...) that files pull in with `using`, and a same-named local shadows them, an error under `-Wshadow`. The filter's characteristics (`x()`, `p()`, `r()`, ...) and the properties named after them are the established mathematical notation and are the exception.
- No `_t` suffix on types: name a type after its domain (`position`, `box`, `delay`), not its role with a suffix.
- Commit messages follow `[tag] short imperative description` — a lowercase bracketed tag naming the area touched (`[element]`, `[plugin]`, `[model]`, `[test]`, `[sample]`, `[cicd]`, `[cmake]`, `[documentation]`, `[support]`, ...; `git log --oneline` has the established vocabulary). Match it rather than inventing `Category: ...` or `type(scope):` styles.
- One concern per pull request, however small. PR/issue bodies and other GitHub-rendered Markdown use hard line breaks — a newline in the middle of a paragraph renders as `<br>`, so wrapped prose arrives as a ragged column. Write one paragraph per line there.
- Keep PR descriptions concise: what changes and why, in a sentence or a short paragraph, in simple terms, and in less than 1500 characters. Don't restate the diff, list the files touched, or add summary, test plan, or checklist sections: the diff and CI already show them. Don't cross-reference another project, or its pull requests and issues, unless the change has a strong and direct dependency on it, such as a change of a fetched dependency it requires.
