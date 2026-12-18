# Library: config commands (obj only)
add_library(config_cmd INTERFACE)

target_sources(config_cmd INTERFACE
  cmds.c
)

target_link_libraries(config_cmd INTERFACE
  config
  cmd
  SD_FatFs
  pico_stdlib
)