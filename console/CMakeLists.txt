cmake_minimum_required(VERSION 3.20)
project(tenzobypass LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

if(NOT DEFINED OPENSSL_ROOT_DIR)
    if(EXISTS "C:/Program Files/FireDaemon OpenSSL 4")
        set(OPENSSL_ROOT_DIR "C:/Program Files/FireDaemon OpenSSL 4")
    elseif(EXISTS "C:/Program Files/OpenSSL-Win64")
        set(OPENSSL_ROOT_DIR "C:/Program Files/OpenSSL-Win64")
    endif()
endif()

find_package(OpenSSL REQUIRED)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OPENSSL_INCLUDE_DIR}
)

set(CORE_SOURCES
    src/net/tls.cpp
    src/proxy/interceptor.cpp
    src/emu/installer.cpp
    src/emu/injector.cpp
    src/auth/auth.cpp
    src/crypto/rsa_aes.cpp
)

add_executable(tenzobypass ${CORE_SOURCES} src/main.cpp)
target_link_libraries(tenzobypass PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    ws2_32
    crypt32
    winhttp
    psapi
)

set_target_properties(tenzobypass PROPERTIES
    OUTPUT_NAME "tenzobypass"
    CXX_EXTENSIONS OFF
)
