add_executable(derby-sweep sweep.cpp)
target_link_libraries(derby-sweep PRIVATE derby::core derby_warnings)
