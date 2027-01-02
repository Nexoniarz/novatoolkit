#
# Finds the Android NDK and compiles with it: -DCMAKE_TOOLCHAIN_FILE=.../ntk-android-toolchain.cmake
#
# ANDROID_ABI is arm64-v8a if you don't say (x86_64 for emulators). See docs/android.md.
#
# Copyright 2026-2027 by the NovaToolkit authors.
#
# This library is free software. Distribution and use rights are outlined in
# the file "COPYING" which should have been included with this file.
#

include(${CMAKE_CURRENT_LIST_DIR}/ntk-android.cmake)
ntk_android_ndk(NTK_ANDROID_NDK)
if(NOT ANDROID_ABI)
  set(ANDROID_ABI arm64-v8a)
endif()
if(NOT ANDROID_PLATFORM)
  set(ANDROID_PLATFORM ${NTK_ANDROID_MIN_SDK})
endif()
if(NOT ANDROID_STL)
  set(ANDROID_STL c++_static)
endif()
include(${NTK_ANDROID_NDK}/build/cmake/android.toolchain.cmake)
