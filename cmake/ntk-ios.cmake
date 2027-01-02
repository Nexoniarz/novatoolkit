#
# Makes an iOS app of a program: ntk_ios_app(target [NAME "My App"] [ID org.example.myapp]
# [VERSION 1.0]). See docs/ios.md.
#
# Copyright 2026-2027 by the NovaToolkit authors.
#
# This library is free software. Distribution and use rights are outlined in
# the file "COPYING" which should have been included with this file.
#

set(NTK_IOS_DIR ${CMAKE_CURRENT_LIST_DIR} CACHE INTERNAL "where ntk-ios.cmake is")

function(ntk_ios_app TARGET_)
  if(NOT IOS)
    return()
  endif()
  cmake_parse_arguments(A "" "NAME;ID;VERSION" "" ${ARGN})
  if(NOT A_NAME)
    set(A_NAME ${TARGET_})
  endif()
  if(NOT A_ID)
    string(REPLACE "_" "-" A_ID "org.novatoolkit.${TARGET_}")
  endif()
  if(NOT A_VERSION)
    set(A_VERSION 1.0)
  endif()
  file(GLOB NTK_FONTS ${NTK_IOS_DIR}/fonts/*.ttf)
  if(NOT NTK_FONTS)
    file(GLOB NTK_FONTS ${NTK_IOS_DIR}/../third_party/fonts/ibm-plex/*.ttf)
  endif()
  set_target_properties(${TARGET_} PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST ${NTK_IOS_DIR}/ntk-ios-Info.plist.in
    MACOSX_BUNDLE_BUNDLE_NAME "${A_NAME}"
    MACOSX_BUNDLE_GUI_IDENTIFIER ${A_ID}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${A_VERSION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${A_VERSION}
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER ${A_ID}
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2")
  if(NTK_FONTS)                                  # NTK's fonts go into the app
    target_sources(${TARGET_} PRIVATE ${NTK_FONTS})
    set_source_files_properties(${NTK_FONTS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources HEADER_FILE_ONLY TRUE)
  endif()
endfunction()
