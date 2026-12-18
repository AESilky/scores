# Library: Hardware Runtime `hwrt` (obj only)
add_library(hwrt INTERFACE)

target_sources(hwrt INTERFACE
    hwrt.c
)

target_link_libraries(hwrt INTERFACE
    pico_stdlib
)
