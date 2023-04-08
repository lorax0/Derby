add_executable(derby main.cpp options.cpp)
target_link_libraries(derby PRIVATE derby::core derby_warnings)
target_compile_definitions(derby PRIVATE DERBY_VERSION="${PROJECT_VERSION}")

include(GNUInstallDirs)
install(TARGETS derby RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
