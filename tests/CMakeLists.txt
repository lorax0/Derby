include(FetchContent)

FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    DOWNLOAD_EXTRACT_TIMESTAMP ON)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(derby_tests
    city_test.cpp
    geometry_test.cpp
    image_test.cpp
    lattice_test.cpp
    options_test.cpp
    population_test.cpp
    rng_test.cpp
    terrain_test.cpp)
target_link_libraries(derby_tests PRIVATE derby::core derby_cli_options derby_warnings
    GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(derby_tests DISCOVERY_TIMEOUT 30)

set(DERBY_CLI $<TARGET_FILE:derby>)
add_test(NAME cli.help COMMAND ${DERBY_CLI} --help)
set_tests_properties(cli.help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: derby")

add_test(NAME cli.version COMMAND ${DERBY_CLI} --version)
set_tests_properties(cli.version PROPERTIES PASS_REGULAR_EXPRESSION "^derby ${PROJECT_VERSION}")

add_test(NAME cli.run COMMAND ${DERBY_CLI} --fans 300 --years 5 --seed 7)
set_tests_properties(cli.run PROPERTIES PASS_REGULAR_EXPRESSION "segregation")

add_test(NAME cli.load COMMAND ${DERBY_CLI} --load ${PROJECT_SOURCE_DIR}/examples/two-streets.txt
    --size 40 --years 3 --seed 1 --quiet)
set_tests_properties(cli.load PROPERTIES PASS_REGULAR_EXPRESSION "Year 3")

add_test(NAME cli.warsaw COMMAND ${DERBY_CLI} --map warsaw --pull 0.3 --fans 500 --years 5 --seed 2)
set_tests_properties(cli.warsaw PROPERTIES PASS_REGULAR_EXPRESSION "the Vistula splits the city")

add_test(NAME cli.lattice COMMAND ${DERBY_CLI} --model lattice --width 30 --years 5 --seed 2)
set_tests_properties(cli.lattice PROPERTIES PASS_REGULAR_EXPRESSION "Derby lattice: 30 x 30 cells")

add_test(NAME cli.bad-file COMMAND ${DERBY_CLI} --load ${CMAKE_CURRENT_SOURCE_DIR}/data/bad.txt)
set_tests_properties(cli.bad-file PROPERTIES WILL_FAIL ON)

add_test(NAME cli.bad-option COMMAND ${DERBY_CLI} --tolerance 2)
set_tests_properties(cli.bad-option PROPERTIES WILL_FAIL ON)

add_test(NAME cli.outputs COMMAND ${CMAKE_COMMAND}
    -DDERBY=${DERBY_CLI} -DOUT=${CMAKE_CURRENT_BINARY_DIR}/cli-outputs
    -P ${CMAKE_CURRENT_SOURCE_DIR}/cli_outputs.cmake)
