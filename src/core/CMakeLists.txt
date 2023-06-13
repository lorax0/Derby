add_library(derby_core
    city.cpp
    geometry.cpp
    image.cpp
    lattice.cpp
    population.cpp
    rng.cpp
    terrain.cpp)
add_library(derby::core ALIAS derby_core)

target_include_directories(derby_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(derby_core PUBLIC cxx_std_23)
target_link_libraries(derby_core PRIVATE derby_warnings)
if(NOT MSVC)
    target_compile_options(derby_core PRIVATE -ffp-contract=off)
endif()
