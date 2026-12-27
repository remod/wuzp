# Quickstart

This page builds a first program with *wuzp* and [Eigen](https://eigen.tuxfamily.org/): a CMake project of two files, which you can copy as they are.
CI builds and runs these project files with these commands in a plain Ubuntu 24.04 container that has only the dependencies below, and compares the output with the one shown here.
It uses the checkout of *wuzp* in place of the download and the clone; [`ci/quickstart.sh`](https://github.com/remod/wuzp/blob/master/ci/quickstart.sh) lists the differences.

## Install the dependencies

*wuzp* is header-only and needs a C++20 compiler (it is tested with GCC 11 to 15, Clang 14 to 21, Apple Clang and MSVC) and CMake 3.22 or newer.
The core, including *wuzp*'s own units, has no dependencies; each backend is an optional component with the library it adapts (see [Backends](backends.md)).
This page uses the Eigen backend, so install Eigen 3.4 or 5 first: *wuzp* does not download it, and only provides the component `eigen`, the target `wuzp::eigen`, if it finds Eigen.

=== "Ubuntu"

    On Ubuntu 22.04 or newer:

    ```bash
    sudo apt update
    sudo apt install build-essential cmake git libeigen3-dev
    ```

=== "macOS"

    With Apple Clang and git from the Command Line Tools for Xcode (`xcode-select --install`), and [Homebrew](https://brew.sh/):

    ```bash
    brew install cmake eigen
    ```

=== "vcpkg"

    With a clone of [vcpkg](https://vcpkg.io/), e.g. on Windows (the vcpkg that comes with Visual Studio only has manifest mode):

    ```bash
    git clone https://github.com/microsoft/vcpkg.git
    ./vcpkg/bootstrap-vcpkg.sh    # On Windows: .\vcpkg\bootstrap-vcpkg.bat
    ./vcpkg/vcpkg install eigen3  # On Windows: .\vcpkg\vcpkg install eigen3
    ```

    Then add vcpkg's toolchain file to every `cmake -S` command below: `-D CMAKE_TOOLCHAIN_FILE=<path of the clone>/scripts/buildsystems/vcpkg.cmake`.

## Create the project

The project is a directory with two files, `CMakeLists.txt` and `quantity.cpp`.
`CMakeLists.txt` gets *wuzp* in one of two ways:

=== "FetchContent"

    With CMake's [FetchContent](https://cmake.org/cmake/help/latest/module/FetchContent.html), which downloads *wuzp* when the project is configured:

    ```cmake title="CMakeLists.txt"
    --8<-- "docs/quickstart/fetchcontent/CMakeLists.txt"
    ```

=== "find_package"

    Or install *wuzp* once, with the components whose dependencies were found, here `eigen`:

    ```bash
    git clone --branch v1.1.0 https://github.com/remod/wuzp.git
    cmake -S wuzp -B wuzp/build
    sudo cmake --install wuzp/build
    ```

    This installs into `/usr/local`, on Windows into `C:/Program Files/wuzp`, from a prompt with administrator rights instead of `sudo`.
    To install elsewhere, add `--prefix <directory>` to `cmake --install`, and `-D CMAKE_PREFIX_PATH=<directory>` to the `cmake -S` of the project.
    The project then finds *wuzp* with [`find_package`](https://cmake.org/cmake/help/latest/command/find_package.html):

    ```cmake title="CMakeLists.txt"
    --8<-- "docs/quickstart/find_package/CMakeLists.txt"
    ```

    Configuring *wuzp* lists the components that it installs, here `enabled backends: eigen`.
    If it did not find Eigen, `find_package` fails with "Component 'eigen' is not installed": install Eigen, then configure and install *wuzp* again.

The program, which is [`examples/quantity.cpp`](https://github.com/remod/wuzp/blob/master/examples/quantity.cpp):

```cpp title="quantity.cpp"
--8<-- "examples/quantity.cpp"
```

## Build and run

In the directory of the project:

```bash
cmake -S . -B build
cmake --build build
./build/quantity
```

With Visual Studio, the program is `build\Debug\quantity.exe`.
It prints the force, then the weight, a vector in `World`, both in N:

```text
--8<-- "docs/quickstart/output.txt"
```

## The program

A program includes `<wuzp/wuzp.hpp>`, the core and the transformations, one units backend, `<wuzp_units/Unit.hpp>`, `<wuzp_boost/Unit.hpp>` or `<wuzp_mp_units/Unit.hpp>`, and one value matrix backend, `<wuzp_eigen/ValueMatrix.hpp>` or `<wuzp_blitz/ValueMatrix.hpp>`.
The comments in the program show code that does not compile, with its error.

A quantity is a value with a unit; `QuantityD<Unit>` has a `double` value, `QuantityF` a `float` and `QuantityI` an `int`.
The value matrix backend defines them, e.g. `wuzp_eigen::QuantityD`, since the value is stored in a matrix of its library.

Vectors, points and the other tensors are expressed in a coordinate system, which is a type named after an identifier of your own, like `World` in the program:

```cpp
struct World {};
using WorldFrame = wuzp::CoordinateSystem<World>;
using Position = wuzp::PositionPoint3<wuzp_eigen::ValueMatrix, double, WorldFrame>;
using Displacement = wuzp::PositionVector3<wuzp_eigen::ValueMatrix, double, WorldFrame>;

const Position start{1.0, 2.0, 3.0};
const Position end{4.0, 6.0, 3.0};
const Displacement displacement = end - start;  // The difference of two points is a vector.
const auto distance = displacement.norm();      // A length, 5 m.
```

The operations return evaluated results, so storing them in `auto` is safe.

## Components and options

When *wuzp* is configured, a backend is enabled if its dependency is found.
`-D WUZP_WITH_EIGEN=ON` requires it and `OFF` disables it, and likewise `WUZP_WITH_BLITZ`, `WUZP_WITH_BOOST` and `WUZP_WITH_MP_UNITS`.

| Component | Target | Dependency |
| --- | --- | --- |
| core, including *wuzp*'s own units | `wuzp::wuzp` | none |
| `eigen` | `wuzp::eigen` | Eigen 3.4 or 5 |
| `blitz` | `wuzp::blitz` | Blitz++ 1.0.2 or newer |
| `boost` | `wuzp::boost` | Boost 1.74 or newer (Boost.Units) |
| `mp_units` | `wuzp::mp_units` | mp-units 2.5 or newer, which needs GCC 12 or Clang 16 (but not 19) or newer |

## Examples and tests

The [examples](https://github.com/remod/wuzp/tree/master/examples) are built with the tests, by the presets `<compiler>-<units>-eigen`, which need the dependencies of the tests too (see [CONTRIBUTING.md](https://github.com/remod/wuzp/blob/master/CONTRIBUTING.md#building-and-testing)):

```bash
cmake --preset gcc-wuzp-eigen
cmake --build --preset gcc-wuzp-eigen
./build/gcc-wuzp-eigen/examples/example_transformation
```

The [unit tests](https://github.com/remod/wuzp/tree/master/tests/src) cover every feature, and the [compile tests](https://github.com/remod/wuzp/tree/master/tests/compile_tests/cases) show what does not compile, each with the error message it expects.
