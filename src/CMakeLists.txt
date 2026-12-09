set(CORE_SOURCE_FILES
  Mumble.pb-c.c
  ban.c
  channel.c
  client.c
  conf.c
  crypt.c
  globals.c
  log.c
  memory.c
  messagehandler.c
  messages.c
  pds.c
  server.c
  timer.c
  util.c
  voicetarget.c
)

if(SSL STREQUAL "mbedtls4" OR (SSL STREQUAL "mbedtls" AND USE_MBEDTLS4))
  list(APPEND CORE_SOURCE_FILES ssli_mbedtls4.c)
elseif(SSL STREQUAL "mbedtls3" OR SSL STREQUAL "mbedtls")
  list(APPEND CORE_SOURCE_FILES ssli_mbedtls.c)
elseif(SSL STREQUAL "gnutls")
  list(APPEND CORE_SOURCE_FILES ssli_gnutls.c)
else()
  list(APPEND CORE_SOURCE_FILES ssli_openssl.c)
endif()

if(USE_SHAREDMEMORY_API)
  list(APPEND CORE_SOURCE_FILES sharedmemory.c)
endif(USE_SHAREDMEMORY_API)

configure_file(config.h.in ${CMAKE_CURRENT_BINARY_DIR}/config.h)

# Keep everything except main() in a library so the unit tests can use the
# real implementations instead of copies or stubs.
add_library(umurmur_core STATIC ${CORE_SOURCE_FILES})
add_executable(${PROJECT_NAME} main.c)

set_target_properties(umurmur_core ${PROJECT_NAME} PROPERTIES
  C_STANDARD 99
  C_STANDARD_REQUIRED YES
  C_EXTENSIONS YES
)

target_compile_definitions(umurmur_core PUBLIC
  _GNU_SOURCE
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(umurmur_core PUBLIC
    -Wall
    -Wextra
    -Wformat=2
    -Wpointer-arith
    -Wundef
  )
endif()

target_include_directories(umurmur_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_BINARY_DIR}
  ${LIBCONFIG_INCLUDE_DIR}
  ${PROTOBUFC_INCLUDE_DIR}
  ${SSLIMP_INCLUDE_DIR}
)

target_link_libraries(umurmur_core PUBLIC
  ${LIBCONFIG_LIBRARIES}
  ${PROTOBUFC_LIBRARIES}
  ${SSLIMP_LIBRARIES}
  ${LIBRT}
  ${CRYPTO_LIBRARIES}
)

target_link_libraries(${PROJECT_NAME} PRIVATE umurmur_core)

install(TARGETS ${PROJECT_NAME}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
