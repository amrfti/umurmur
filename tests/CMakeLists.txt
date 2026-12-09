set(TEST_SOURCES
  test_client_tokens.c
  test_conf_ban.c
  test_crypt.c
  test_memory.c
  test_messages.c
  test_pds.c
  test_timer.c
  test_util.c
  test_voicetarget.c
)

foreach(test_source ${TEST_SOURCES})
  get_filename_component(test_name ${test_source} NAME_WE)
  add_executable(${test_name} ${test_source})
  target_link_libraries(${test_name} PRIVATE umurmur_core)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

add_test(NAME umurmurd-testconfig-valid
  COMMAND $<TARGET_FILE:umurmurd> -t -c ${CMAKE_CURRENT_SOURCE_DIR}/data/valid.conf
)
add_test(NAME umurmurd-testconfig-invalid
  COMMAND $<TARGET_FILE:umurmurd> -t -c ${CMAKE_CURRENT_SOURCE_DIR}/data/invalid.conf
)
set_tests_properties(umurmurd-testconfig-invalid PROPERTIES WILL_FAIL TRUE)

add_test(NAME umurmurd-testconfig-missing
  COMMAND $<TARGET_FILE:umurmurd> -t -c ${CMAKE_CURRENT_SOURCE_DIR}/data/missing.conf
)
set_tests_properties(umurmurd-testconfig-missing PROPERTIES WILL_FAIL TRUE)
