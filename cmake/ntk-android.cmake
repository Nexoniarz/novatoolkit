#
# Makes an Android app (an .apk) of a program built with NTK. No Gradle. See docs/android.md.
#
#   ntk_android_app(target [NAME "My App"] [ID org.example.myapp] [ICON icon.png] [VERSION 1.0]
#     [VERSION_CODE 1] [ASSETS folder...] [PERMISSIONS android.permission.INTERNET...]
#     [LIBS x86_64=other/libmyapp.so...] [RELEASE] [KEYSTORE my.jks] [PASSWORD_ENV NTK_KEY_PASSWORD] [ALL])
#
#     The target is a library: add_library(myapp SHARED ...). Makes the targets
#       myapp-apk       <build folder>/myapp.apk; ALL: with every build
#       myapp-install   puts it on the phone that is plugged in
#       myapp-run       and starts it
#     LIBS: the same program built for other processors, to go into the same app.
#     KEYSTORE: your key, for a store; its password is read from the environment. Without it, the debug key.
#
# As a script it makes an .apk of finished libraries; the names are the same:
#
#   cmake "-DLIBS=arm64-v8a=a/libmyapp.so;x86_64=b/libmyapp.so" -DID=org.example.myapp
#         "-DNAME=My App" -DOUT=myapp.apk -P ntk-android.cmake
#
# Both need the Android SDK (platforms, build-tools) and a JDK, 17 or newer.
#
# Copyright 2026-2027 by the NovaToolkit authors.
#
# This library is free software. Distribution and use rights are outlined in
# the file "COPYING" which should have been included with this file.
#

if(CMAKE_SCRIPT_MODE_FILE)
  cmake_minimum_required(VERSION 3.20)
endif()
set(NTK_ANDROID_DIR ${CMAKE_CURRENT_LIST_DIR})
if(NOT CMAKE_SCRIPT_MODE_FILE)
  set(NTK_ANDROID_DIR ${CMAKE_CURRENT_LIST_DIR} CACHE INTERNAL "where ntk-android.cmake is")
endif()
set(NTK_ANDROID_MIN_SDK 26)                       # Android 8

function(ntk_android_sdk OUT_)
  foreach(d "$ENV{ANDROID_HOME}" "$ENV{ANDROID_SDK_ROOT}" "$ENV{HOME}/Android/Sdk" "$ENV{HOME}/Library/Android/sdk" "$ENV{LOCALAPPDATA}/Android/Sdk")
    if(d AND IS_DIRECTORY "${d}")
      file(TO_CMAKE_PATH "${d}" d)
      set(${OUT_} "${d}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
  message(FATAL_ERROR "No Android SDK found: set the environment variable ANDROID_HOME")
endfunction()

function(ntk_android_newest FOLDER WHAT OUT_)
  file(GLOB found LIST_DIRECTORIES true "${FOLDER}/*[0-9]*")
  list(SORT found COMPARE NATURAL)
  if(NOT found)
    message(FATAL_ERROR "The Android SDK has no ${WHAT} (sdkmanager or Android Studio installs it)")
  endif()
  list(GET found -1 last)
  set(${OUT_} "${last}" PARENT_SCOPE)
endfunction()

function(ntk_android_ndk OUT_)
  if(NOT "$ENV{ANDROID_NDK_HOME}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{ANDROID_NDK_HOME}" ndk)
  else()
    ntk_android_sdk(sdk)
    ntk_android_newest("${sdk}/ndk" NDK ndk)
  endif()
  set(${OUT_} "${ndk}" PARENT_SCOPE)
endfunction()

function(ntk_android_app TARGET_)
  if(NOT ANDROID)
    return()
  endif()
  set(one NAME ID ICON VERSION VERSION_CODE KEYSTORE PASSWORD_ENV)
  set(many ASSETS PERMISSIONS LIBS)
  cmake_parse_arguments(A "RELEASE;ALL" "${one}" "${many}" ${ARGN})
  if(NOT A_NAME)
    set(A_NAME ${TARGET_})
  endif()
  if(NOT A_ID)
    string(MAKE_C_IDENTIFIER "${TARGET_}" A_ID)
    set(A_ID org.novatoolkit.${A_ID})
  endif()
  foreach(file ICON KEYSTORE)
    if(A_${file})
      get_filename_component(A_${file} "${A_${file}}" ABSOLUTE)
    endif()
  endforeach()
  foreach(list ASSETS LIBS)                       # full paths: they are used elsewhere
    set(full)
    foreach(f IN LISTS A_${list})
      string(REGEX MATCH "^([^=/]+=)?(.*)$" f "${f}")
      get_filename_component(path "${CMAKE_MATCH_2}" ABSOLUTE)
      list(APPEND full "${CMAKE_MATCH_1}${path}")
    endforeach()
    set(A_${list} ${full})
  endforeach()
  set(apk ${CMAKE_BINARY_DIR}/${TARGET_}.apk)
  set(libs "${ANDROID_ABI}=$<TARGET_FILE:${TARGET_}>")
  foreach(l IN LISTS A_LIBS)
    string(APPEND libs "$<SEMICOLON>${l}")
  endforeach()
  set(arguments "-DLIBS=${libs}" -DOUT=${apk} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/${TARGET_}-apk.dir)
  foreach(v ${one} ${many} RELEASE)
    if(NOT v STREQUAL "LIBS" AND A_${v})
      string(REPLACE ";" "$<SEMICOLON>" value "${A_${v}}")
      list(APPEND arguments "-D${v}=${value}")
    endif()
  endforeach()
  file(GLOB java ${NTK_ANDROID_DIR}/java/org/novatoolkit/ntk/*.java ${NTK_ANDROID_DIR}/../src/drivers/Android/java/org/novatoolkit/ntk/*.java)
  add_custom_command(OUTPUT ${apk}
    COMMAND ${CMAKE_COMMAND} ${arguments} -P ${NTK_ANDROID_DIR}/ntk-android.cmake
    DEPENDS ${TARGET_} ${java} ${A_ICON} ${NTK_ANDROID_DIR}/ntk-android.cmake
    COMMENT "Making ${TARGET_}.apk"
    VERBATIM)
  if(A_ALL)
    add_custom_target(${TARGET_}-apk ALL DEPENDS ${apk})
  else()
    add_custom_target(${TARGET_}-apk DEPENDS ${apk})
  endif()
  ntk_android_sdk(sdk)
  set(adb ${sdk}/platform-tools/adb)
  add_custom_target(${TARGET_}-install COMMAND ${adb} install -r -g ${apk} DEPENDS ${apk} USES_TERMINAL VERBATIM)
  add_custom_target(${TARGET_}-run
    COMMAND ${adb} install -r -g ${apk}
    COMMAND ${adb} shell am start -S -n ${A_ID}/org.novatoolkit.ntk.NtkActivity
    DEPENDS ${apk} USES_TERMINAL VERBATIM)
endfunction()

# ------------------------------------------------------------------ the script

if(NOT CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  return()
endif()

foreach(v LIBS ID NAME OUT)
  if(NOT DEFINED ${v})
    message(FATAL_ERROR "ntk-android.cmake needs -D${v}=... (see its first lines)")
  endif()
endforeach()
if(NOT ID MATCHES "^[A-Za-z][A-Za-z0-9_]*(\\.[A-Za-z][A-Za-z0-9_]*)+$")
  message(FATAL_ERROR "'${ID}' isn't an app id like org.example.myapp")
endif()
if(NOT VERSION)
  set(VERSION 1.0)
endif()
if(NOT VERSION_CODE)
  set(VERSION_CODE 1)
endif()
if(NOT PASSWORD_ENV)
  set(PASSWORD_ENV NTK_KEY_PASSWORD)
endif()
foreach(v OUT WORK ICON KEYSTORE)
  if(${v})
    get_filename_component(${v} "${${v}}" ABSOLUTE)
  endif()
endforeach()
if(NOT WORK)
  set(WORK "${OUT}.dir")
endif()

ntk_android_sdk(sdk)
ntk_android_ndk(ndk)
ntk_android_newest("${sdk}/build-tools" build-tools tools)
ntk_android_newest("${sdk}/platforms" platform platform)
get_filename_component(target "${platform}" NAME)
string(REGEX MATCH "[0-9]+" target "${target}")
set(jar_file ${platform}/android.jar)
foreach(t javac java jar keytool)
  find_program(${t}_program ${t} HINTS "$ENV{JAVA_HOME}/bin" NO_CACHE)
  if(NOT ${t}_program)
    message(FATAL_ERROR "${t} is missing: install a JDK (17 or newer)")
  endif()
endforeach()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/classes" "${WORK}/assets/fonts" "${WORK}/lib")

function(run)
  execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE bad OUTPUT_VARIABLE said ERROR_VARIABLE said)
  if(bad)
    list(GET ARGN 0 what)
    message(FATAL_ERROR "${what} failed:\n${said}")
  endif()
endfunction()

# the program, for each processor
file(GLOB strip ${ndk}/toolchains/llvm/prebuilt/*/bin/llvm-strip*)
set(names)
foreach(l IN LISTS LIBS)
  string(REGEX MATCH "^([^=]+)=(.+)$" l "${l}")
  if(NOT l OR NOT EXISTS "${CMAKE_MATCH_2}")
    message(FATAL_ERROR "LIBS needs PROCESSOR=FILE.so for each processor, got ${LIBS}")
  endif()
  set(abi ${CMAKE_MATCH_1})
  get_filename_component(path "${CMAKE_MATCH_2}" REALPATH)
  get_filename_component(file "${CMAKE_MATCH_2}" NAME)
  list(APPEND names ${file})
  file(MAKE_DIRECTORY "${WORK}/lib/${abi}")
  if(strip)
    list(GET strip 0 s)
    run(${s} --strip-unneeded -o lib/${abi}/${file} ${path})
  else()
    file(COPY_FILE "${path}" "${WORK}/lib/${abi}/${file}")
  endif()
endforeach()
list(REMOVE_DUPLICATES names)
list(LENGTH names n)
if(NOT n EQUAL 1)
  message(FATAL_ERROR "The libraries for all processors need the same name, not ${names}")
endif()
string(REGEX REPLACE "^lib|\\.so$" "" library "${names}")

function(quoted OUT_ TEXT)
  string(REPLACE "&" "&amp;" t "${TEXT}")
  string(REPLACE "<" "&lt;" t "${t}")
  string(REPLACE ">" "&gt;" t "${t}")
  string(REPLACE "\"" "&quot;" t "${t}")
  set(${OUT_} "\"${t}\"" PARENT_SCOPE)
endfunction()
quoted(name "${NAME}")
quoted(version "${VERSION}")
quoted(lib "${library}")
set(permissions)
foreach(p android.permission.POST_NOTIFICATIONS ${PERMISSIONS})
  string(APPEND permissions "  <uses-permission android:name=\"${p}\"/>\n")
endforeach()
set(icon)
if(ICON)
  set(icon " android:icon=\"@mipmap/icon\"")
endif()
set(debuggable true)
if(RELEASE)
  set(debuggable false)
endif()
file(WRITE "${WORK}/AndroidManifest.xml" "<?xml version=\"1.0\" encoding=\"utf-8\"?>
<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\" package=\"${ID}\"
    android:versionCode=\"${VERSION_CODE}\" android:versionName=${version}>
  <uses-sdk android:minSdkVersion=\"${NTK_ANDROID_MIN_SDK}\" android:targetSdkVersion=\"${target}\"/>
  <uses-feature android:name=\"android.hardware.touchscreen\" android:required=\"false\"/>
${permissions}  <application android:label=${name}${icon} android:hasCode=\"true\" android:supportsRtl=\"true\"
      android:extractNativeLibs=\"false\" android:enableOnBackInvokedCallback=\"true\"
      android:debuggable=\"${debuggable}\" android:theme=\"@android:style/Theme.DeviceDefault.DayNight\">
    <activity android:name=\"org.novatoolkit.ntk.NtkActivity\" android:exported=\"true\" android:launchMode=\"singleTop\"
        android:resizeableActivity=\"true\" android:windowSoftInputMode=\"adjustResize\"
        android:configChanges=\"orientation|screenSize|smallestScreenSize|screenLayout|density|fontScale|uiMode|keyboard|keyboardHidden|navigation|layoutDirection|locale|colorMode|touchscreen\">
      <meta-data android:name=\"org.novatoolkit.lib\" android:value=${lib}/>
      <intent-filter>
        <action android:name=\"android.intent.action.MAIN\"/>
        <category android:name=\"android.intent.category.LAUNCHER\"/>
      </intent-filter>
    </activity>
  </application>
</manifest>
")

# NTK's part in Java
foreach(d ${CMAKE_CURRENT_LIST_DIR}/java ${CMAKE_CURRENT_LIST_DIR}/../src/drivers/Android/java)
  file(GLOB_RECURSE sources ${d}/*.java)
  if(sources)
    break()
  endif()
endforeach()
run(${javac_program} -nowarn -Xlint:-options --release 11 -cp ${jar_file} -d classes ${sources})
file(GLOB_RECURSE classes "${WORK}/classes/*.class")
run(${java_program} -cp ${tools}/lib/d8.jar com.android.tools.r8.D8 --release --lib ${jar_file}
    --min-api ${NTK_ANDROID_MIN_SDK} --output . ${classes})

# fonts, and what the app brings
foreach(d ${CMAKE_CURRENT_LIST_DIR}/fonts ${CMAKE_CURRENT_LIST_DIR}/../third_party/fonts/ibm-plex)
  file(GLOB fonts ${d}/*.ttf)
  if(fonts)
    file(COPY ${fonts} DESTINATION "${WORK}/assets/fonts")
    break()
  endif()
endforeach()
foreach(a IN LISTS ASSETS)
  get_filename_component(a "${a}" ABSOLUTE)
  file(COPY "${a}/" DESTINATION "${WORK}/assets")
endforeach()
set(more)
if(ICON)
  file(MAKE_DIRECTORY "${WORK}/res/mipmap-xxxhdpi")
  configure_file("${ICON}" "${WORK}/res/mipmap-xxxhdpi/icon.png" COPYONLY)
  run(${tools}/aapt2 compile --dir res -o res.zip)
  set(more res.zip)
endif()
run(${tools}/aapt2 link -I ${jar_file} --manifest AndroidManifest.xml -A assets -o app.apk ${more})
run(${jar_program} --update --file app.apk --no-compress --no-manifest classes.dex lib)      # Android maps it from the .apk
run(${tools}/zipalign -f -P 16 4 app.apk aligned.apk)

# signed
if(KEYSTORE)
  set(key "${KEYSTORE}")
  set(password env:${PASSWORD_ENV})
else()
  set(key "$ENV{HOME}/.android/debug.keystore")
  if(WIN32)
    file(TO_CMAKE_PATH "$ENV{USERPROFILE}/.android/debug.keystore" key)
  endif()
  set(password pass:android)
  if(NOT EXISTS "${key}")                         # as Android Studio makes it
    get_filename_component(d "${key}" DIRECTORY)
    file(MAKE_DIRECTORY "${d}")
    run(${keytool_program} -genkeypair -keystore ${key} -storepass android -keypass android -alias androiddebugkey
        -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US")
  endif()
endif()
get_filename_component(d "${OUT}" DIRECTORY)
file(MAKE_DIRECTORY "${d}")
run(${java_program} -jar ${tools}/lib/apksigner.jar sign --ks ${key} --ks-pass ${password} --out ${OUT} aligned.apk)
file(REMOVE "${OUT}.idsig")
file(REMOVE_RECURSE "${WORK}")
message(STATUS "Made ${OUT}")
