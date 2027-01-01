[![CI-Windows](https://github.com/nerudaj/dgm-template/actions/workflows/ci-windows.yml/badge.svg?branch=main)](https://github.com/nerudaj/dgm-template/actions/workflows/ci-windows.yml) [![CI-Android](https://github.com/nerudaj/dgm-template/actions/workflows/ci-android.yml/badge.svg?branch=main)](https://github.com/nerudaj/dgm-template/actions/workflows/ci-android.yml)

# dgm project template

## Table of Contents

- [Project structure](#project-structure)
- [Customizing template](#customizing-template)
- [Propagating CMake variables into native code](#propagating-cmake-variables-into-native-code)
- [Building for Windows](#building-for-windows)
  - [Dependencies](#dependencies)
  - [Setup](#setup)
- [Building for Android](#building-for-android)
  - [Dependencies](#dependencies-1)
  - [Setup](#setup-1)
  - [Signing APKs](#signing-apks)
- [Building for Ubuntu](#building-for-ubuntu)
  - [Dependencies](#dependencies-2)
  - [Setup](#setup-2)
- [Known issues](#known-issues)

## Project structure

 * `assets` - All runtime assets that will be packaged and distributed with the game go here. If you respect the structure of subfolders, your assets will be autoloaded into `dgm::ResourceManager` on start of the app.
 * `assets-private` - Assets that should be under version control, but not directly installed with the game, such as application icon or project files for Gimp or similar programs.
 * `bin-android` - Contains entire project structure for Android Studio to work with. The only thing you should meddle with in there is `Main.cpp` in `cppcore` folder. Nothing else doesn't need touching.
 * `bin-windows` - Contains `Main.cpp` for Windows app.
 * `cmake` - Contains utility CMake files.
 * `lib` - Contains the entire code of the application.
 * `tests` - Contains unit testing source codes.

## Documentaiton

Follow [this link](docs/Readme.md)

### Customizing template

Start with `cmake/vars.cmake` file. Change the project name variable (affects name of the Windows solution, name of the app and name of the build target in the solution).

You can toy with other project names and compilation flags, but the default should work well.

If you plan to deploy on Android, change the value of `ANDROID_ORG` as well.

### Propagating CMake variables into native code

If you need to reference certain CMake variable values in native code, add them to `lib/misc/CMakeVars.hpp.in`. During configure, this file is configured into `lib/misc/CMakeVars.hpp` and you can include it easily in code through `#include <misc/CMakeVars.hpp>`.

## Building for Windows

### Dependencies

* Visual Studio 2022 (v17.12+) with platform toolset v143
* CMake v4.4.0+
* Optional: NSIS v3+ (for packaging)

### IDE integration

Just open the repo in MSVC and select "Build (MSVC Debug)" preset (or the Release one).

### Building from the command line

```sh
# if USE_NSIS=ON, configures cpack to use NSIS instead of zip (generates installer)
cmake --build --preset msvc [-D USE_NSIS=ON]
cmake --build --preset build-msvc-debug
```

> Use preset build-msvc-release to build the optimized version of the binary

This will generate a `<project-name>.sln` file inside `_build`. You can open it in Visual Studio and work from there. When you use `-D USE_NSIS=ON`, then CPack would use NSIS (must be installed) instead of Zip for packaging.

## Building for Android

### Dependencies

* Java SDK 11
* Android NDK
* CMake v4.4.0+
* Gradle is fetched automatically through gradlew

### Setup

Configure cmake:

```sh
cmake -B _build . -D BUILD_ANDROID=ON
```

After that you can open the `_build` folder as a project in Android Studio and continue from there. Or you can directly invoke Gradle and build from the command line:

```sh
gradlew build
cpack
```

### Signing APKs

The `Release-Android` pipeline is capable of automatically signing the release APKs for you, provided you have appropriate secrets defined for this repo. Read [this guide](docs/ApkSigning.md) for more details.

## Building for Ubuntu

Unlike on Windows, SFML doesn't automatically fetch its depenendencies on Linux. Therefore you need to install following packages first:

```sh
apt install libxrandr-dev libxcursor-dev libxi-dev libudev-dev libfreetype-dev libflac-dev libvorbis-dev libgl1-mesa-dev libegl1-mesa-dev libfreetype-dev libharfbuzz-dev libc++-dev libmbedtls-dev libssh2-1-dev
```

Then you can leverage clang build presets:

```sh
cmake --preset clang-debug
cmake --build --preset build-clang-debug
```

## Known issues

* Graphic assets bigger than 1024 px in a single dimension will make unit tests in CI fail, since there are some sanity tests that are loading resources and the build agents don't have enough VRAM.
* On Ubuntu, font/container sizes are hardcoded values, instead of being polled from system properties like on Android or Windows. PRs implementing this are welcome.
* On Ubuntu, current working directory is used for storing settings/save data. It should point to some temp directory. PRs implementing this are welcome.
