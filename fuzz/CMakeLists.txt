add_executable(population_fuzz population_fuzz.cpp)
target_link_libraries(population_fuzz PRIVATE derby::core)
target_compile_options(population_fuzz PRIVATE -fsanitize=fuzzer)
target_link_options(population_fuzz PRIVATE -fsanitize=fuzzer)
