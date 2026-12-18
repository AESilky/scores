# SilkyDESIGN Scoreboard primary project build (CMake) file.
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize pico_sdk from installed location
# (note this can come from environment, CMake cache etc)
set(PICO_BOARD pico)  # Regular RP Pico
#set(PICO_BOARD pico2)  # RP2350 Pico2
#set(PICO_BOARD kb2040)  # Adafruit RP2040 Kee Boar
set(PICO_USE_MALLOC_MUTEX 1)
set(PICO_QUEUE_MAX_LEVEL 1)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  message(STATUS "Building in Debug mode. (EAS)")
  # Use fully-deoptimized debug build for true single-step and data viewing.
  set(PICO_DEOPTIMIZED_DEBUG 1)
  # Add debug-specific compiler flags and definitions
  add_compile_options(
    -O0     # No optimizations
  )
  add_compile_definitions(DEBUG_MODE)
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
  message(STATUS "Building in Release mode. (EAS)")
  set(PICO_DEOPTIMIZED_DEBUG 0)
  add_compile_options(
    -O2     # Optimize
  )
  add_compile_definitions(NDEBUG)
else()
    message(STATUS "Building with unknown configuration: ${CMAKE_BUILD_TYPE}")
endif()


# Pull in SDK (must be before project)
include(pico_sdk_import.cmake)

if (PICO_SDK_VERSION_STRING VERSION_LESS "2.2.0")
    message(FATAL_ERROR "Raspberry Pi Pico SDK version 2.2.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
endif()

set(VERSION "1.0")
set(NAME_BASE "Scores")

project(${NAME_BASE} C CXX ASM)

# Initialize the SDK
pico_sdk_init()

option(SHELL_ENABLE "Enable optional shell functionality" ON)

# Use 'target_include_directories` rather than `include_directories`
#include_directories(
#)
set(PICO_INCLUDES
)

# Include paths for the entire application
set(APP_INCLUDES
  ${CMAKE_CURRENT_LIST_DIR}/include
  ${CMAKE_CURRENT_LIST_DIR}/app/scorekeeper/include
  ${CMAKE_CURRENT_LIST_DIR}/config/include
  ${CMAKE_CURRENT_LIST_DIR}/cmt/include
  ${CMAKE_CURRENT_LIST_DIR}/curswitch/include
  ${CMAKE_CURRENT_LIST_DIR}/debugging/include
  ${CMAKE_CURRENT_LIST_DIR}/dskops/include
  ${CMAKE_CURRENT_LIST_DIR}/hwrt/include
  ${CMAKE_CURRENT_LIST_DIR}/panel/include
  ${CMAKE_CURRENT_LIST_DIR}/picohlp/include
  ${CMAKE_CURRENT_LIST_DIR}/lib/sd_card/sd_driver
  ${CMAKE_CURRENT_LIST_DIR}/lib/sd_card/ff15/source
  ${CMAKE_CURRENT_LIST_DIR}/lib/sd_card/include
  ${CMAKE_CURRENT_LIST_DIR}/lib/shell/src/include
  ${CMAKE_CURRENT_LIST_DIR}/net/include
  ${CMAKE_CURRENT_LIST_DIR}/rc/include
  ${CMAKE_CURRENT_LIST_DIR}/setup/include
)

# Our Modules (direct functionality)
set(CORE_LIBS
  config
  cmt
  curswitch
  debugging
  display
  app
  hwrt
  net
  picoutil
  rc
)

#
# Pico Libraries/Modules
set(PICO_LIBS
  hardware_adc
  hardware_clocks
  hardware_dma
  hardware_exception
  hardware_pio
  hardware_rtc
  hardware_spi
  hardware_timer
  pico_multicore
  pico_stdlib
  pico_stdio_uart
  pico_stdio_usb
)
#
# Top-level sources
#
set(TL_SRC
main.c
board.c
multicore.c
spi_ops.c
util.c
)

add_compile_options(
  -Wall
  -Wno-format               # int != int32_t as far as the compiler is concerned
  -Wno-unused-function
  -Wno-maybe-uninitialized
  #-H                       # list include header paths
)
add_compile_definitions(
  PICO_INCLUDE_RTC_DATETIME=1
  PICO_MALLOC_PANIC
  PICO_USE_MALLOC_MUTEX
  PICO_QUEUE_MAX_LEVEL
  PICO_USE_STACK_GUARDS
  PICO_STACK_SIZE=4096
  PICO_CORE1_STACK_SIZE=4096
  #PICO_DEBUG_MALLOC
  PICO_MAX_SHARED_IRQ_HANDLERS=6u
  PICO_STDIO_USB_CONNECTION_WITHOUT_DTR
  PICO_STDIO_USB_SUPPORT_CHARS_AVAILABLE_CALLBACK
  #DEBUG_TRACE_ENABLE
)

# External libraries
add_subdirectory(lib/sd_card)
add_subdirectory(lib/shell/src) # shell or shell_stub

# Local libraries (additional sources)
add_subdirectory(app)
add_subdirectory(config)
add_subdirectory(cmt)
add_subdirectory(curswitch)
add_subdirectory(debugging)
add_subdirectory(display)
add_subdirectory(dskops)
add_subdirectory(gfx)
add_subdirectory(hwrt)
add_subdirectory(net)
add_subdirectory(panel)
add_subdirectory(picohlp)
add_subdirectory(rc)
add_subdirectory(setup)
add_subdirectory(test)

# Add executable.
add_executable(scores
  ${TL_SRC}
)

pico_set_program_name(scores ${NAME_BASE})
pico_set_program_version(scores ${VERSION})

# Use the UART while using the Picoprobe
#  Once the ZigBee module is to be used, use the USB for stdio.
#  UART is used to communicate with ZigBee module.
pico_enable_stdio_uart(scores 1)
pico_enable_stdio_usb(scores 0)

# Add the required include file paths for this module
target_include_directories(scores SYSTEM PUBLIC
  ${PICO_INCLUDES}
  ${CMAKE_CURRENT_LIST_DIR}
  ${APP_INCLUDES}
)
# Add the libraries required by the system to the build
target_link_libraries(scores
  ${CORE_LIBS}
  ${PICO_LIBS}
  ${EXT_LIBS}
)
if(${PICO_BOARD} STREQUAL "pico_w")
target_link_libraries(scores
  pico_cyw43_arch_lwip_threadsafe_background
)
endif()

if(SHELL_ENABLE)
    target_compile_definitions(scores PUBLIC SHELL_ENABLE)
endif()

#pico_set_linker_script(scores ${CMAKE_SOURCE_DIR}/memmap_scores_custom.ld)
pico_add_extra_outputs(scores)


############################################################################
# Debug Version
#
# Add executable (output) for Debug Mode enabled by default
#
add_executable(scores_db
  ${TL_SRC}
)
pico_set_program_name(scores_db "${NAME_BASE}_DB")
pico_set_program_version(scores_db ${VERSION})
target_compile_definitions(scores_db PUBLIC
	DEBUG_MODE=1
)

# Use the UART while using the Picoprobe
#  Once the ZigBee module is to be used, use the USB for stdio.
#  UART is used to communicate with ZigBee module.
pico_enable_stdio_uart(scores 1)
pico_enable_stdio_usb(scores 0)

# Add the required include file paths for this module
target_include_directories(scores_db SYSTEM PUBLIC
  ${PICO_INCLUDES}
  ${CMAKE_CURRENT_LIST_DIR}
  ${APP_INCLUDES}
)
# Link in the Modules/Libraries for the top-level
target_link_libraries(scores_db
  ${CORE_LIBS}
  ${PICO_LIBS}
  ${EXT_LIBS}
)
if(${PICO_BOARD} STREQUAL "pico_w")
target_link_libraries(scores_db
  pico_cyw43_arch_lwip_threadsafe_background
)
endif()

if(SHELL_ENABLE)
    target_compile_definitions(scores_db PUBLIC SHELL_ENABLE)
endif()

pico_add_extra_outputs(scores_db)

