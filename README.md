# Campi

This will build on a raspberry pi. With the gstreamer dependencies and the prerec loop plugin dependency it was just
too difficult to get this going with a cross-compiler. In order to prioritze the problem of building a recorder
I decided to just build this within a raspberry pi.

Its a little slow on a Raspberry Pi 4 but I'm guessing will be faster in a raspberry pi 5. 

## Dependencies

### Homebrew
Install homebrew on the raspberry pi since the project relies on a recent version of gstreamer libraries that 
can be installed with homebrew. 
The CMakeLists.txt will setup pkgconfig to look for its sysroot and 

#### Gstreamer
Install gstreamer using 

```bash
brew install gstreamer
```

#### Conan
We use Conan to create the cmake presets and to pull in dependencies like spdlog, etc.

```bash
brew install conan
```
### gst-prerec-loop

This is my plugin to allow for a pre-event recording loop.

Clone the repository somewhere

```bash
git clone https://github.com/KartikAiyer/gst_pre_record_loop.git
```

This plugin also depends on Gstreamer and also expects this to be installed by homebrew. When configured,
it will be setup to install the plugin in the same location as gstreamer based on what pkg-config reports.

This has a CMakePreset file and the goal will be to build and install the plugin in the gstreamer
installtion from homebrew.

```bash
cmake --preset=release && cmake --build --preset=release -j$(nproc) && cmake install
```

# Build Instructions

The build folder will be `build`. 

## Conan

You will have to invoke conan to get the dependencies and setup the `build` folder. You can build debug and release versions.
Conan will generate a CMakePreset file along with preset profiles that you can invoke with CMake either on the command line 
or in VS Code or any other IDE. 

**Debug:**

```bash
conan install . --build=missing --settings=build_type=Debug
```
This will create a CMake Preset `conan-debug`

**Release:**

```bash
conan install . --build=missing --settings=build_type=Release
```
This will create a CMake Preset `conan-release`

## Build

**Debug**

```bash
cmake --preset=conan-debug && cmake --build --preset=conan-debug
```
Executable can be found in `build/Debug`

**Release**

```bash
cmakd --preset=conan-release && cmake --build --preset=conan-release
```
Executable can be found in `build/Release`

# Dev Container Setup

The cross-platform build is meant to run within a linux based continer. I 
couldn't get it to build on the Mac for the gcc version that bookwork 
libraries were built with. (I didn't manage to build the gcc version on my MAC).
Instead I cretaed a separate devconainer based project and 
built the toolchain targeting linux and put its intsallation folder in this project.

I could just use the devcontainer in VSCode, but I want to run nvim inside the
devcontainer and use that. So my dockerfile is a lot larger in order to run 
nvim with my specific nvim configuration.

