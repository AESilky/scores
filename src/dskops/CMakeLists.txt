# Library: Disk Operations (higher level functionality for the SD and FATFS libraries)
add_library(dskops INTERFACE)

target_sources(dskops INTERFACE
    dskops.c
)

target_include_directories(dskops INTERFACE
  ${CMAKE_CURRENT_LIST_DIR}
  ${CMAKE_CURRENT_LIST_DIR}/../
  lib/sd_card/ff15/source/
)

target_link_libraries(dskops INTERFACE
    SD_FatFs
    pico_stdlib
)

if(SHELL_ENABLE)
    target_link_libraries(dskops INTERFACE
      disk_cmd
    )
    add_subdirectory(cmd)
endif()

