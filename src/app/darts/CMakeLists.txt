# Library: Darts (obj only)
add_library(darts INTERFACE)

target_sources(darts INTERFACE
    darts.c
)

target_include_directories(darts INTERFACE
  ${CMAKE_CURRENT_LIST_DIR}/include
)

target_link_libraries(darts INTERFACE
    display
    score_panel
    segments7
    pico_stdlib
)
