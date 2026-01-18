# Locate ManyMouse library

find_path(MANYMOUSE_INCLUDE_DIR manymouse.h)
find_library(MANYMOUSE_LIBRARY NAMES manymouse)
if (NOT "${MANYMOUSE_INCLUDE_DIR}" STREQUAL "" AND NOT "${MANYMOUSE_LIBRARY}" STREQUAL "")
    set(MANYMOUSE_FOUND 1)
else()
    set(MANYMOUSE_FOUND 0)
endif()
mark_as_advanced(MANYMOUSE_FOUND)
