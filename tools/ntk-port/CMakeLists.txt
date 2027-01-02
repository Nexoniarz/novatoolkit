# ntk-port: turns a program written for FLTK into one for NTK, by changing the names.
#
# Copyright 2026-2027 by the NovaToolkit authors.
#
# This library is free software. Distribution and use rights are outlined in
# the file "COPYING" which should have been included with this file.

add_executable(ntk-port ntk-port.cxx)
target_compile_features(ntk-port PRIVATE cxx_std_17)
install(TARGETS ntk-port RUNTIME DESTINATION ${NTK_BINDIR})
