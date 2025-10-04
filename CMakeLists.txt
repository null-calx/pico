cmake_minimum_required(VERSION 3.13...3.27)

# initialize pico-sdk from submodule
# note: this must happen before project()
include(pico_sdk_import.cmake)

project(my_project)

# initialize the Raspberry Pi Pico SDK
pico_sdk_init()

# ---

add_executable(hello_world
  src/hello_world.c
)

# Add pico_stdlib library which aggregates commonly used features
target_link_libraries(hello_world pico_stdlib)

# enable usb output, disable uart output
pico_enable_stdio_usb(hello_world 1)

# create map/bin/hex/uf2 file in addition to ELF.
pico_add_extra_outputs(hello_world)

# ---

add_executable(blink
  src/blink.c
)

# Add pico_stdlib library which aggregates commonly used features
target_link_libraries(blink pico_stdlib)

# enable usb output, disable uart output
pico_enable_stdio_usb(blink 1)

# create map/bin/hex/uf2 file in addition to ELF.
pico_add_extra_outputs(blink)

# ---

add_executable(gameoflife
  src/gameoflife.c
)

# Add pico_stdlib library which aggregates commonly used features
target_link_libraries(gameoflife pico_stdlib hardware_i2c)

# enable usb output, disable uart output
pico_enable_stdio_usb(gameoflife 1)

# create map/bin/hex/uf2 file in addition to ELF.
pico_add_extra_outputs(gameoflife)

