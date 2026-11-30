add_executable(derby-sweep sweep.cpp)
target_link_libraries(derby-sweep PRIVATE derby::core derby_warnings)

if(MINGW)
    target_link_libraries(derby-sweep PRIVATE stdc++exp)
endif()
