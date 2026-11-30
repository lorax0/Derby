add_library(derby_cli_options STATIC options.cpp)
target_include_directories(derby_cli_options PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(derby_cli_options PUBLIC derby::core PRIVATE derby_warnings)

add_executable(derby main.cpp)
target_link_libraries(derby PRIVATE derby_cli_options derby_warnings)
target_compile_definitions(derby PRIVATE DERBY_VERSION="${PROJECT_VERSION}")

include(GNUInstallDirs)
install(TARGETS derby RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(MINGW)
    target_link_libraries(derby PRIVATE stdc++exp)
endif()
