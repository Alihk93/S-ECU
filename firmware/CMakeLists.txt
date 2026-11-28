# S-ECU — OBD-II multi-protocol diagnostic interface (ESP32-S3, ESP-IDF v6.1)
cmake_minimum_required(VERSION 3.22)

# Set by hand: in this repo `git describe` would report the old dashboard tag.
set(PROJECT_VER "0.0.1")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Build only the components main (and later ours) actually require.
idf_build_set_property(MINIMAL_BUILD ON)
project(s_ecu)
