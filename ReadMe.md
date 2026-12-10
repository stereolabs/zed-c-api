## C API

This package lets you use the ZED stereo and monocular cameras in C. The C API is a wrapper around the ZED SDK which is written in C++ optimized code.

## Getting started

- First, download the latest version of the ZED SDK on [stereolabs.com](https://www.stereolabs.com/developers/release/).
- For more information, read the ZED [API documentation](https://www.stereolabs.com/docs/api/index.html).

## Prerequisites

To start using the ZED SDK in C, you will need to install the following dependencies on your system:

- [ZED SDK 5.6](https://www.stereolabs.com/developers/release/) and its dependency [CUDA](https://developer.nvidia.com/cuda-downloads)

## Installing the C API

#### Windows

- Create a "build" folder in the source folder
- Open cmake-gui and select the source and build folders
- Generate the Visual Studio `Win64` solution
- Open the resulting solution
- Build the solution in **Release** mode
- Build **INSTALL**.

#### Linux

Open a terminal in the root directory and execute the following command:
```
    mkdir build
    cd build
    cmake ..
    make
    sudo make install
```


## Use the C api

- Link your project to the sl_zed_c library
- Import the c interface in your code like this :

```
  #include <sl/c_api/zed_interface.h>
```

### Monocular cameras

- Monocular cameras use the same sl_zed_c library
- Import the monocular interface alongside the stereo one:

```
  #include <sl/c_api/zed_interface.h>
  #include <sl/c_api/zed_one_interface.h>
```

- Monocular functions are prefixed with `sl_one_` and mirror their stereo `sl_` counterparts
- Monocular cameras use their own `camera_id` slots, independent from the stereo ones
- `zed_interface.h` is still needed for `sl_mat_*()`, `sl_free()` and the process-wide timestamp clock functions

### Run the tutorials

The [tutorials](https://github.com/stereolabs/zed-examples/tree/master/tutorials) provide simple projects to show how to use each module of the ZED SDK.

## Support

If you need assistance go to our Community site at https://community.stereolabs.com/
