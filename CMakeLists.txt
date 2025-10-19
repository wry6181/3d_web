set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

cmake_minimum_required(VERSION 3.15)
project(
  server_sb_web
  VERSION 1.0
  DESCRIPTION "server"
  LANGUAGES CXX
)

# Global settings
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Let thirdparty/CMakeLists.txt handle all third-party dependencies
add_subdirectory(thirdparty)

# Create an interface library
add_library(server_sb_web INTERFACE)
target_link_libraries(server_sb_web INTERFACE nlohmann_json::nlohmann_json)

add_subdirectory(server)

# Enable folders in IDEs
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
