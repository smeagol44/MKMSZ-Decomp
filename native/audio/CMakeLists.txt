# Operation Delta XIII: WESS audio foundations. A standalone library and a
# private demonstration tool. Nothing here is linked into the aurora
# application or installed with it, and no cartridge data is compiled in.
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
set(audio_generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/project.py" "${audio_generated}"
                COMMAND_ERROR_IS_FATAL ANY)
file(STRINGS "${audio_generated}/sources.txt" audio_inputs)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/project.py" ${audio_inputs}) # functions.tsv is tracked by player/

add_library(wess_audio STATIC wess_bank.c vadpcm.c wess_sequencer.c wess_synth.c wess_wav.c recovered.c)
target_include_directories(wess_audio PUBLIC . PRIVATE "${audio_generated}")
if(NOT WIN32)
  target_link_libraries(wess_audio PUBLIC m)
endif()
aurora_warnings(wess_audio)

# Private: needs the owner's image at run time. Never run in CI with media.
add_executable(wess_render wess_render.c)
target_link_libraries(wess_render PRIVATE wess_audio)
aurora_warnings(wess_render)
# The parent links the pinned SDL3 for --play. A POST_BUILD command must be
# declared in the directory that creates the target.
if(WIN32 AND AURORA_APP AND NOT AURORA_SYSTEM_SDL)
  add_custom_command(TARGET wess_render POST_BUILD COMMAND ${CMAKE_COMMAND}
    -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:wess_render>)
endif()

if(BUILD_TESTING)
  add_executable(wess_audio_test ../tests/wess_audio.c)
  target_link_libraries(wess_audio_test PRIVATE wess_audio)
  aurora_warnings(wess_audio_test)
  add_test(NAME wess_audio COMMAND wess_audio_test "${CMAKE_CURRENT_BINARY_DIR}/wess_audio_test.wav")
  # Supported-input contract: any image other than the clean one is refused.
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/not_the_image.z64" "not a cartridge image\n")
  add_test(NAME wess_render_refuses_other_images
           COMMAND wess_render --rom "${CMAKE_CURRENT_BINARY_DIR}/not_the_image.z64" --verify)
  set_tests_properties(wess_render_refuses_other_images PROPERTIES
                       PASS_REGULAR_EXPRESSION "is not the clean USA Rev. 0 big-endian image")
  # Output contract: an existing file, here the supplied image, is never replaced.
  add_test(NAME wess_render_refuses_existing_output
           COMMAND wess_render --rom "${CMAKE_CURRENT_BINARY_DIR}/not_the_image.z64" --event 1
                   --wav "${CMAKE_CURRENT_BINARY_DIR}/not_the_image.z64")
  set_tests_properties(wess_render_refuses_existing_output PROPERTIES
                       PASS_REGULAR_EXPRESSION "already exists; choose a new output file")
endif()
