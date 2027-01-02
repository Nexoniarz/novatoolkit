# ntk-theme: writes NTK's colours for GTK and Qt apps.
#
# Copyright 2026-2027 by the NovaToolkit authors.
#
# This library is free software. Distribution and use rights are outlined in
# the file "COPYING" which should have been included with this file.

add_executable(ntk-theme ntk-theme.cxx)
target_link_libraries(ntk-theme PRIVATE ntk::ntk)
install(TARGETS ntk-theme RUNTIME DESTINATION ${NTK_BINDIR})
