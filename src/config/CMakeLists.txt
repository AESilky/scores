# Library: config (obj only)
add_library(config INTERFACE)

target_sources(config INTERFACE
  config.c
  config_fops.c
  config_hndlr.c
)

target_link_libraries(config INTERFACE
  SD_FatFs
  pico_stdlib
)
if(SHELL_ENABLE)
    target_link_libraries(config INTERFACE
      config_cmd
    )
    add_subdirectory(cmd)
endif()
