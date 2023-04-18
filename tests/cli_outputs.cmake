file(REMOVE_RECURSE ${OUT})
file(MAKE_DIRECTORY ${OUT})
execute_process(
    COMMAND ${DERBY} --fans 200 --years 2 --seed 3 --pixels 64 --quiet
        --gif ${OUT}/run.gif --frames ${OUT}/frames --save ${OUT}/final.txt
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "derby exited with ${result}")
endif()

file(READ ${OUT}/run.gif gif_header LIMIT 6 HEX)
if(NOT gif_header STREQUAL "474946383961")
    message(FATAL_ERROR "run.gif does not start with GIF89a")
endif()

file(GLOB frames ${OUT}/frames/year-*.ppm)
list(LENGTH frames frame_count)
if(frame_count LESS 1)
    message(FATAL_ERROR "no PPM frames were written")
endif()

file(STRINGS ${OUT}/final.txt lines REGEX "^[0-9]")
list(LENGTH lines fan_count)
if(NOT fan_count EQUAL 200)
    message(FATAL_ERROR "final.txt lists ${fan_count} fans, expected 200")
endif()

execute_process(
    COMMAND ${DERBY} --load ${OUT}/final.txt --years 0 --quiet
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "final.txt does not load back")
endif()
