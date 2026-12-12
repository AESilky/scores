# SilkyDESIGN Scoreboard primary project build (CMake) file.
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize pico_sdk from installed location
# (note this can come from environment, CMake cache etc)
#set(PICO_PLATFORM "rp2040-arm-s")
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

project(SD_Programmer C CXX ASM)

# Initialize the SDK
pico_sdk_init()

set(VERSION "1.0")
set(NAME_BASE "Scores")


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
# Local libraries (additional sources)
add_subdirectory(be)
add_subdirectory(config)
add_subdirectory(cmt)
add_subdirectory(curswitch)
add_subdirectory(display)
add_subdirectory(gfx)
add_subdirectory(net)
add_subdirectory(panel)
add_subdirectory(rc)
add_subdirectory(setup)
add_subdirectory(term)
add_subdirectory(test)
add_subdirectory(util)
add_subdirectory(ui)

# Add executable.
add_executable(scores
  main.c
  board.c
  debug_support.c
  spi_ops.c
)

pico_set_program_name(scores ${NAME_BASE})
pico_set_program_version(scores ${VERSION})

# Use the UART while using the Picoprobe
#  Once the ZigBee module is to be used, use the USB for stdio.
#  UART is used to communicate with ZigBee module.
pico_enable_stdio_uart(scores 1)
pico_enable_stdio_usb(scores 0)

# Add the required include file paths to the build
include_directories(
  ${CMAKE_CURRENT_LIST_DIR}
  ${PICO_SDK_PATH}/lib/lwip/src/include
  ${PICO_SDK_PATH}/src/common/pico_stdlib/include
  ${PICO_SDK_PATH}/src/rp2_common/hardware_adc/include
  ${PICO_SDK_PATH}/src/rp2_common/hardware_dma/include
  ${PICO_SDK_PATH}/src/rp2_common/hardware_spi/include
  ${PICO_SDK_PATH}/src/rp2_common/hardware_i2c/include
  ${PICO_SDK_PATH}/src/rp2_common/hardware_pio/include
  ${PICO_SDK_PATH}/src/rp2_common/hardware_pwm/include
  ${PICO_SDK_PATH}/src/rp2_common/hardware_rtc/include
  ${PICO_SDK_PATH}/src/rp2_common/pico_cyw43_arch/include
  ${PICO_SDK_PATH}/src/rp2_common/pico_multicore/include
  ${PICO_SDK_PATH}/src/rp2040/hardware_structs/include
  lib/sd_card/sd_driver
  lib/sd_card/ff15/source
)

# Add the libraries required by the system to the build
target_link_libraries(scores
  be
  config
  cmd
  cmt
  curswitch
  display
  fonts
  gfx
  net
  rc
  score_panel
  scorekeeper
  scores_test
  segments7
  setup
  term
  ui
  util
  hardware_adc
  hardware_clocks
  hardware_exception
  hardware_i2c
  hardware_pio
  hardware_spi
  hardware_timer
  pico_multicore
  pico_stdlib
  SD_FatFs
)
if(${PICO_BOARD} STREQUAL "pico_w")
target_link_libraries(scores
  pico_cyw43_arch_lwip_threadsafe_background
)
endif()

#pico_set_linker_script(scores ${CMAKE_SOURCE_DIR}/memmap_scores_custom.ld)

pico_add_extra_outputs(scores)
