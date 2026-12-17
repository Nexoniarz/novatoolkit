#
# Macro used by the CMake build system for NovaToolkit (NTK).
# Originally written by Michael Surette
#
# Copyright 1998-2024 by Bill Spitzak and others.
#
# This library is free software. Distribution and use rights are outlined in
# the file "COPYING" which should have been included with this file.  If this
# file is missing or damaged, see the license at:
#
#     https://www.fltk.org/COPYING.php
#
# Please see the following page on how to report bugs and issues:
#
#     https://www.fltk.org/bugs.php
#

#######################################################################
# n_add_library - add a static or shared library to the build
#======================================================================
#
# Input:
#
#   LIBNAME: name of the library, including 'ntk_' prefix if applicable.
#
#   LIBTYPE: either "STATIC" or "SHARED"
#
#   SOURCES: Files needed to build the library
#
# Output:
#
#   NTK_LIBRARIES or NTK_LIBRARIES_SHARED (in parent scope)
#
# This function adds the given library to the build, adds it to
# either NTK_LIBRARIES or NTK_LIBRARIES_SHARED, respectively,
# and "exports" the modified variable to the parent scope.
#
# For each library an alias is defined (see comment below).
#
#######################################################################

function(n_add_library LIBNAME LIBTYPE SOURCES)

  # message(STATUS "Building library  **************** ${LIBNAME} ${LIBTYPE}")

  set(suffix "")
  if(LIBTYPE STREQUAL "SHARED")
    set(suffix "-shared")
  endif()

  set(TARGET_NAME ${LIBNAME}${suffix})

  ## Strip 'ntk_' from target name (if it exists in the name)
  ## and use the result as EXPORT_NAME property. This makes it
  ## easy to export library targets ntk::ntk and ntk::images
  ## rather than ntk::ntk_images.

  string(REPLACE "ntk_" "" EXPORT_NAME ${TARGET_NAME})

  if(MSVC)
    set(OUTPUT_NAME_DEBUG   "${LIBNAME}d")
  else()
    set(OUTPUT_NAME_DEBUG   "${LIBNAME}")
  endif(MSVC)

  set(OUTPUT_NAME_RELEASE "${LIBNAME}")

  add_library(${TARGET_NAME} ${LIBTYPE} ${SOURCES})

  # Create an alias 'ntk::alias_name' for the library
  # where 'alias_name' is the library name without the prefix 'ntk_'
  #
  # e.g. 'ntk'               -> 'ntk::ntk'
  # and  'ntk-shared'        -> 'ntk::ntk-shared'
  # but  'ntk_images'        -> 'ntk::images'
  # and  'ntk_images-shared' -> 'ntk::images-shared'

  if(NOT (LIBNAME STREQUAL "ntk"))
    string(REPLACE "ntk_" "" alias_name ${LIBNAME})
  else()
    set(alias_name ${LIBNAME})
  endif()
  set(alias_name "ntk::${alias_name}${suffix}")

  add_library(${alias_name} ALIAS ${TARGET_NAME})

  if(0)
    n_debug_var(TARGET_NAME)
    n_debug_var(LIBTYPE)
    n_debug_var(alias_name)
    # n_debug_var(SOURCES)
  endif()

  # Target properties for all libraries

  # Set 'PRIVATE' target compile definitions for the library
  # so they are not inherited by consumers

  target_compile_definitions(${TARGET_NAME} PRIVATE "NTK_LIBRARY")

  # NTK's headers use C++11 (lambdas, std::function)

  target_compile_features(${TARGET_NAME} PUBLIC cxx_std_11)

  # Set PUBLIC include and linker directories

  if(0) # DEBUG
    message(STATUS "n_add_library and alias         : ntk::${alias_name} ALIAS ${TARGET_NAME}")
    n_debug_var(TARGET_NAME)
    n_debug_var(NTK_INCLUDE_DIRS)
    n_debug_var(CMAKE_CURRENT_BINARY_DIR)
    n_debug_var(CMAKE_CURRENT_SOURCE_DIR)
    n_debug_var(NTK_BUILD_INCLUDE_DIRECTORIES)
  endif()

  # Special handling for the core 'ntk' library,
  # no matter if it's SHARED or STATIC
  # FIXME: maybe this should be in src/CMakeLists.txt (?)

  if(LIBNAME STREQUAL "ntk")

    target_include_directories(${TARGET_NAME} PUBLIC
      $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/..>
      $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
      $<INSTALL_INTERFACE:include>
    )

    ### FIXME: why does the simplified else() block not work?
    ### Needs investigation, using 'if(1)' for now...

    if(1)

      foreach(dir ${NTK_BUILD_INCLUDE_DIRECTORIES})
        target_include_directories(${TARGET_NAME} PRIVATE
          $<BUILD_INTERFACE:${dir}>
        )
      endforeach()

    else()

      ### This generates a wrong string in property INTERFACE_INCLUDE_DIRECTORIES:
      ### ... $<INSTALL_INTERFACE:include>;/git/ntk/modern-cmake/src/$<BUILD_INTERFACE:/usr/include/freetype2; ...
      ### ... --- OK ---------------------^^^^^^^ WRONG ^^^^^^^^^^^^^^-------- would be OK -------------------- ...
      ### End of string: ';/usr/include/libpng16' (WRONG: missing '>')
      ### I don't see anything wrong with this statement though but
      ### maybe I'm missing something. Albrecht, Jan 22 2024

      target_include_directories(${TARGET_NAME} PRIVATE
        $<BUILD_INTERFACE:${NTK_BUILD_INCLUDE_DIRECTORIES}>
      )

    endif()

    target_link_directories(${TARGET_NAME} PUBLIC
      $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/../lib>
      $<INSTALL_INTERFACE:lib>
    )

    if(APPLE AND NOT NTK_BACKEND_X11)
      foreach(item ${NTK_COCOA_FRAMEWORKS})
        target_link_libraries(${TARGET_NAME} PUBLIC "${item}")
      endforeach()
    endif()

    # we must link ntk with cairo if Cairo or Wayland is enabled (or both)
    if(NTK_HAVE_CAIRO OR NTK_USE_CAIRO)
      target_include_directories(${TARGET_NAME} PUBLIC ${PKG_CAIRO_INCLUDE_DIRS})
      target_link_directories   (${TARGET_NAME} PUBLIC ${PKG_CAIRO_LIBRARY_DIRS})
      target_link_libraries     (${TARGET_NAME} PUBLIC ${PKG_CAIRO_LIBRARIES})
    endif()

  endif(LIBNAME STREQUAL "ntk")

  # Set additional target properties for static libraries

  if(LIBTYPE STREQUAL "STATIC")
    set_target_properties(${TARGET_NAME}
      PROPERTIES
      OUTPUT_NAME         ${LIBNAME}
      OUTPUT_NAME_DEBUG   ${OUTPUT_NAME_DEBUG}
      OUTPUT_NAME_RELEASE ${OUTPUT_NAME_RELEASE}
      EXPORT_NAME         ${EXPORT_NAME}
    )
  endif(LIBTYPE STREQUAL "STATIC")

  # Set additional target properties for shared (dynamic) libraries (DLL's)

  if(LIBTYPE STREQUAL "SHARED")
    set_target_properties(${TARGET_NAME} PROPERTIES
      VERSION             ${NTK_VERSION}
      SOVERSION           ${NTK_VERSION_MAJOR}.${NTK_VERSION_MINOR}.${NTK_VERSION_PATCH}
      OUTPUT_NAME         ${LIBNAME}
      OUTPUT_NAME_DEBUG   ${OUTPUT_NAME_DEBUG}
      OUTPUT_NAME_RELEASE ${OUTPUT_NAME_RELEASE}
      EXPORT_NAME         ${EXPORT_NAME}
    )
    # Visual Studio only:
    if(MSVC)
      set_target_properties(${TARGET_NAME} PROPERTIES
        OUTPUT_NAME         ${LIBNAME}_dll
        OUTPUT_NAME_DEBUG   ${LIBNAME}_dlld
        OUTPUT_NAME_RELEASE ${LIBNAME}_dll
      )
      target_compile_definitions(${TARGET_NAME} PUBLIC NTK_DLL)
    endif(MSVC)
  endif(LIBTYPE STREQUAL "SHARED")

  # Debug library output names (optional)
  set(DEBUG_ONAME 0)

  if(DEBUG_ONAME)
    get_target_property(XX_NAME          ${TARGET_NAME} NAME)
    get_target_property(XX_ONAME         ${TARGET_NAME} OUTPUT_NAME)
    get_target_property(XX_ONAME_DEBUG   ${TARGET_NAME} OUTPUT_NAME_DEBUG)
    get_target_property(XX_ONAME_RELEASE ${TARGET_NAME} OUTPUT_NAME_RELEASE)
    get_target_property(XX_EXPORT_NAME   ${TARGET_NAME} EXPORT_NAME)

    message(STATUS "--- DEBUG_ONAME ---")
    n_debug_var(TARGET_NAME)
    n_debug_var(XX_NAME)
    n_debug_var(XX_ONAME)
    n_debug_var(XX_ONAME_DEBUG)
    n_debug_var(XX_ONAME_RELEASE)
    n_debug_var(XX_EXPORT_NAME)
    message(STATUS "--- /DEBUG_ONAME ---")
  endif(DEBUG_ONAME)

  if(MSVC)
    if(NTK_OPTION_LARGE_FILE)
      set_target_properties(${TARGET_NAME} PROPERTIES
        LINK_FLAGS /LARGEADDRESSAWARE
      )
    endif(NTK_OPTION_LARGE_FILE)
  endif(MSVC)

  install(TARGETS ${TARGET_NAME} EXPORT NTK-Targets
    RUNTIME DESTINATION ${NTK_BINDIR}
    LIBRARY DESTINATION ${NTK_LIBDIR}
    ARCHIVE DESTINATION ${NTK_LIBDIR}
  )

  if(LIBTYPE STREQUAL "SHARED")
    list(APPEND NTK_LIBRARIES_SHARED "${TARGET_NAME}")
    set(NTK_LIBRARIES_SHARED "${NTK_LIBRARIES_SHARED}" PARENT_SCOPE)
  else()
    list(APPEND NTK_LIBRARIES "${TARGET_NAME}")
    set(NTK_LIBRARIES "${NTK_LIBRARIES}" PARENT_SCOPE)
  endif()

  if(0)
    n_debug_var(n_add_library_DEBUG)
    n_debug_var(NTK_LIBRARIES)
    n_debug_var(NTK_LIBRARIES_SHARED)
    n_debug_var(n_add_library_END)
    message("")
  endif()

endfunction(n_add_library LIBNAME LIBTYPE SOURCES)
