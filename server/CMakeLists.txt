add_executable(server
  src/main.cpp
)

target_link_libraries(server PRIVATE server_sb_web nlohmann_json::nlohmann_json)

install(TARGETS server DESTINATION bin)
