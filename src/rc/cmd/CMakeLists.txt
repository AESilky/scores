# Library: rc (remote control) (obj only)
add_library(rc_cmd INTERFACE)

target_sources(rc_cmd INTERFACE
    cmds.c
)

target_link_libraries(rc_cmd INTERFACE
    cmd
    rc
    pico_stdlib
)
