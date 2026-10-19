# Setup guide

## Qt Framework

1. Navigate to the [Qt download page](https://www.qt.io/download)
2. Locate and click on the `Go open source` button
3. Scroll down until you see the `Looking for Qt binaries?` header, just above FAQ and download the Online Installer
4. Before opening it, create a Qt account and confirm your email address
5. Run the installer and sign in with your account
6. Agree to the terms and conditions and confirm that you're an individual
7. Select Custom Installation
8. Check the following packages in the `Qt` category:
   - `Qt 6.8.x > MSVC 2022 64-bit` (tested with Qt 6.8.3 and Visual Studio 2022 Build Tools)
   - Alternatively `Qt 6.8.x > MinGW 64-bit` together with `Developer and Designer Tools > MinGW 64-bit` (not tested yet)
9. The project still builds with `Qt 5.15` as well (see below)
10. Proceed with the installation

Instead of the online installer, Qt can also be downloaded without an account using [aqtinstall](https://github.com/miurahr/aqtinstall):

```
pip install aqtinstall
aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 -O C:\Qt
```

## Git

Skip this part if you already have it.

1. Navigate to [Git website](https://git-scm.com/)
2. Download the standalone Windows installer
3. Install with default settings or adjust to your preferences

## Boost

Boost is a collection of C++ libraries that extend the standard library with many useful utility functions. Follow these steps to set it up:

1. Navigate to the [Boost download page](https://www.boost.org/users/download/)
2. Download the source code for Windows
3. Extract the archive and choose a location where you want to keep the source files, for example `C:\boost`

## HDF5 (optional)

The HDF5 import format needs the HDF5 C library, built with the same compiler (MSVC).
Any installation that provides `hdf5-config.cmake` works, for example the official HDF5
binaries or the `hdf5` package of Anaconda (`<anaconda>\Library`). Point CMake at it with
`-DHDF5_ROOT=...`. If HDF5 is not found, PLEview is built without HDF5 import; pass
`-DPLEVIEW_WITH_HDF5=OFF` to skip it explicitly.

## Building the application

1. Navigate to a directory where you want your project files to be located
2. Hold `Ctrl+Shift`, right click and select `Git Bash here`
3. Run the command below:

```
git clone https://github.com/tkazimierczuk-fuw/pleview
```

4. Open Qt Creator, you can check out their tutorials and examples to get familiar with this IDE
5. Select the `Projects` tab and click on the `Open` button
6. Navigate to where you cloned the repository and select the `CMakeLists.txt` file
7. Select the appropriate Qt version and let the IDE configure the project
8. In Qt Creator's CMake settings (or on the `cmake` command line), set `BOOST_ROOT` to your Boost installation, e.g. `-DBOOST_ROOT=C:/boost`
9. In the bottom left, click on `Debug` and change it to `Release`
10. Verify that the project builds succesfully, by running it with `Ctrl+R`

## Building from the command line

From a "x64 Native Tools Command Prompt for VS 2022":

```
cmake -S pleview -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64 -DBOOST_ROOT=C:/boost -DHDF5_ROOT=C:/hdf5
cmake --build build
cmake --install build --prefix C:/pleview-install
```

The install step copies the required Qt libraries next to `pleview.exe` (via `windeployqt`),
together with the MSVC runtime and, if enabled, `hdf5.dll` and its compression libraries.

CMake uses Qt6 if it can find it and falls back to Qt5 otherwise. To choose explicitly, add
`-DQT_VERSION_MAJOR=5` or `-DQT_VERSION_MAJOR=6` (and point `CMAKE_PREFIX_PATH` at that Qt).
