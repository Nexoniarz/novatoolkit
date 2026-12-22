# Saves every design of the project twice and generates its code before and after: the
# places of widgets, the properties and the code have to stay as they are.
# cmake -DNUID=... -DSOURCE=... -DWORK=... -P nuid.cmake

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
set(ENV{HOME} "${WORK}/home")
set(ENV{XDG_CONFIG_HOME} "${WORK}/home")
file(COPY "${SOURCE}/demos" "${SOURCE}/examples" "${SOURCE}/tools/nuid" DESTINATION "${WORK}")
file(GLOB designs "${WORK}/demos/*.fl" "${WORK}/examples/*.fl" "${WORK}/nuid/*.fl")
set(failed 0)

function(nuid)
  execute_process(COMMAND "${NUID}" ${ARGN} WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE out TIMEOUT 60)
  if(NOT result EQUAL 0)
    message(SEND_ERROR "nuid ${ARGN} in ${dir}: ${result}\n${out}")
  endif()
endfunction()

function(same what a b)
  file(READ "${a}" one)
  file(READ "${b}" two)
  if(NOT one STREQUAL two)
    message(SEND_ERROR "${what} changed: ${a} ${b}")
  endif()
endfunction()

foreach(design IN LISTS designs)
  get_filename_component(dir "${design}" DIRECTORY)
  get_filename_component(name "${design}" NAME_WE)
  nuid(-c ${name}.fl)
  file(RENAME "${dir}/${name}.cxx" "${dir}/${name}.cxx.1")
  nuid(-u ${name}.fl)
  file(COPY_FILE "${design}" "${design}.1")
  nuid(-u ${name}.fl)
  same("The design" "${design}.1" "${design}")
  nuid(-c ${name}.fl)
  same("The code" "${dir}/${name}.cxx.1" "${dir}/${name}.cxx")
endforeach()

list(LENGTH designs count)
if(count LESS 20)
  message(SEND_ERROR "Only ${count} designs found")
endif()
message(STATUS "${count} designs")
