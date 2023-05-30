add_executable(derby_web bindings.cpp)
target_link_libraries(derby_web PRIVATE derby::core derby_warnings)
set_target_properties(derby_web PROPERTIES
    OUTPUT_NAME derby
    SUFFIX ".js"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/site)
target_link_options(derby_web PRIVATE
    -lembind
    -sMODULARIZE=1
    -sEXPORT_ES6=1
    -sEXPORT_NAME=createDerby
    -sENVIRONMENT=web
    -sALLOW_MEMORY_GROWTH=1
    -sFILESYSTEM=0)

set(DERBY_SITE_FILES index.html style.css app.js chart.js favicon.svg)
set(DERBY_SITE_OUTPUTS)
foreach(file IN LISTS DERBY_SITE_FILES)
    add_custom_command(
        OUTPUT ${CMAKE_BINARY_DIR}/site/${file}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${PROJECT_SOURCE_DIR}/web/${file} ${CMAKE_BINARY_DIR}/site/${file}
        DEPENDS ${PROJECT_SOURCE_DIR}/web/${file})
    list(APPEND DERBY_SITE_OUTPUTS ${CMAKE_BINARY_DIR}/site/${file})
endforeach()
add_custom_target(derby_site ALL DEPENDS ${DERBY_SITE_OUTPUTS})
