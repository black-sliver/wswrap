# Why write a simple Makefile or bash script if you can write hundreds of lines of CMake?
cmake_minimum_required(VERSION 3.16)

include(FetchContent)
FetchContent_Declare(
        asio
        # v1.16.1:
        #URL https://github.com/chriskohlhoff/asio/archive/a5c5077e44c451ddc8a50c3717e66dcccc92b074.zip)
        # v1.27.0:
        URL https://github.com/chriskohlhoff/asio/archive/f693a3eb7fe72a5f19b975289afc4f437d373d9c.zip)
        # v1.34.2:
        #URL https://github.com/chriskohlhoff/asio/archive/ed6aa8a13d51dfc6c00ae453fc9fb7df5d6ea963.zip)
FetchContent_Declare(
        websocketpp
        URL https://github.com/zaphoyd/websocketpp/archive/4dfe1be74e684acca19ac1cf96cce0df9eac2a2d.zip)

FetchContent_MakeAvailable(asio websocketpp)

add_executable(TestBasic test_basic.cpp)
target_link_libraries(TestBasic
        PRIVATE wswrap)
target_include_directories(TestBasic
        PRIVATE "${asio_SOURCE_DIR}/asio/include"
        PRIVATE ${websocketpp_SOURCE_DIR})

add_executable(TestTLS test_tls.cpp)
target_link_libraries(TestTLS
        PRIVATE wswrap)
target_include_directories(TestTLS
        PRIVATE "${asio_SOURCE_DIR}/asio/include"
        PRIVATE ${websocketpp_SOURCE_DIR})

# Optional: use pre-compiled headers
target_precompile_headers(TestBasic
        PRIVATE "<wswrap.hpp>")

target_precompile_headers(TestTLS
        PRIVATE "<wswrap.hpp>")

# always use std::thread
target_compile_definitions(TestBasic
        PRIVATE _WEBSOCKETPP_CPP11_THREAD_)

target_compile_definitions(TestTLS
        PRIVATE _WEBSOCKETPP_CPP11_THREAD_)

# asio's RFC2818 code is incompatible to OpenSSL 4.x
# when using asio >= 1.16.1, we don't need it and can disable the code by defining the include guard
target_compile_definitions(TestBasic
        PRIVATE ASIO_SSL_RFC2818_VERIFICATION_HPP)

target_compile_definitions(TestTLS
        PRIVATE ASIO_SSL_RFC2818_VERIFICATION_HPP)

# compiler/OS specific libs
if(WIN32 OR MSYS OR MINGW)
    target_link_libraries(TestBasic
            PRIVATE crypt32 # required for system cert loading with OpenSSL
            PRIVATE ws2_32)
    target_link_libraries(TestTLS
            PRIVATE crypt32 # required for system cert loading with OpenSSL
            PRIVATE ws2_32)
endif()
if ((MSVC) AND (MSVC_VERSION GREATER_EQUAL 1914))
    target_compile_options(TestBasic
            PRIVATE "/Zc:__cplusplus" /bigobj)
    target_compile_options(TestTLS
            PRIVATE "/Zc:__cplusplus" /bigobj)
endif()

# find OpenSSL and enable SSL support if found
# NOTE: CMake is complete sh!+ once again. `find_package(OpenSSL 1.1...<4.0)` will not find arch's openssl-3 by itself.
#       Configure with something like the following to test with OpenSSL3:
#         -DOPENSSL_INCLUDE_DIR=/usr/include/openssl-3
#         -DOPENSSL_CRYPTO_LIBRARY=/usr/lib/openssl-3/libcrypto.so
#         -DOPENSSL_SSL_LIBRARY=/usr/lib/openssl-3/libssl.so
find_package(OpenSSL)
if(OpenSSL_FOUND)
    target_link_libraries(TestBasic
            PRIVATE OpenSSL::SSL OpenSSL::Crypto)
    target_link_libraries(TestTLS
            PRIVATE OpenSSL::SSL OpenSSL::Crypto)

    add_custom_target(test_cert
            COMMAND openssl req -nodes -x509 -days 3650 -sha256 -newkey rsa:3072
            -keyout key.pem -out cert.pem
            -subj "/CN=localhost"
            -addext "subjectAltName=DNS:localhost")
    add_custom_target(bad_cert
            COMMAND openssl req -nodes -x509 -days 3650 -sha256 -newkey rsa:3072
            -keyout bad-key.pem -out bad-cert.pem
            -subj "/CN=example.com"
            -addext "subjectAltName=DNS:example.com")

    add_dependencies(TestTLS test_cert bad_cert)
else()
    message(WARNING "Building without SSL support")
    target_compile_definitions(TestBasic
            PRIVATE WSWRAP_NO_SSL)
    target_compile_definitions(TestTLS
            PRIVATE WSWRAP_NO_SSL)
endif()

# find zlib and enable compression support if found
find_package(ZLIB)
if(ZLIB_FOUND)
    target_link_libraries(TestBasic PRIVATE ZLIB::ZLIB)
    target_link_libraries(TestTLS PRIVATE ZLIB::ZLIB)
else()
    target_compile_definitions(TestBasic
            PRIVATE WSWRAP_NO_COMPRESSION)
    target_compile_definitions(TestTLS
            PRIVATE WSWRAP_NO_COMPRESSION)
endif()

# require C++11 support
# target_compile_features(TestBasic PUBLIC cxx_std_11)
# force C++11 for test
set_target_properties(TestBasic PROPERTIES
        CXX_STANDARD 11
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
)

set_target_properties(TestTLS PROPERTIES
        CXX_STANDARD 11
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
)

if(EMSCRIPTEN)
    message("Configuring TestBasic for emscripten")
    # embind requires C++17
    set_target_properties(TestBasic PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED YES
    )
    set_target_properties(TestTLS PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED YES
    )
    target_link_options(TestBasic BEFORE PRIVATE "--bind")
    target_link_options(TestTLS BEFORE PRIVATE "--bind")
endif()

# enable more warnings
if(MSVC)
    target_compile_options(TestBasic PRIVATE /W4)
    target_compile_options(TestTLS PRIVATE /W4)
    # NOTE: we can not do /WX unless we build/install ZLIB
else()
    target_compile_options(TestBasic PRIVATE -Wall -Wextra -Werror)
    target_compile_options(TestTLS PRIVATE -Wall -Wextra -Werror)
endif()
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(TestBasic PRIVATE -Wno-template-id-cdtor)
    target_compile_options(TestTLS PRIVATE -Wno-template-id-cdtor)
    # NOTE: fixing -Wtemplate-id-cdtor would require using a websocketpp fork
endif()

# enable ASAN and UBSAN on compatible platforms
# NOTE: this is expensive in both runtime and compile time
if(NOT MSYS AND NOT MINGW AND NOT MSVC)
    target_compile_options(TestBasic
            PRIVATE -fsanitize=address -fsanitize=undefined)
    target_compile_options(TestTLS
            PRIVATE -fsanitize=address -fsanitize=undefined)
    target_link_options(TestBasic
            PRIVATE -fsanitize=address -fsanitize=undefined)
    target_link_options(TestTLS
            PRIVATE -fsanitize=address -fsanitize=undefined)
endif()

# NOTE: this is very expensive in compile time and memory usage during compile time, so off by default
option(WSWRAP_BUILD_TESTING_ANALYZER "enable -fanalyzer for tests" OFF)

# enable compiler-builtin static analyzer
if(WSWRAP_BUILD_TESTING_ANALYZER AND NOT MSVC)
    target_compile_options(TestBasic
            PRIVATE -fanalyzer)
    target_link_options(TestBasic
            PRIVATE -fanalyzer)
    target_compile_options(TestTLS
            PRIVATE -fanalyzer)
    target_link_options(TestTLS
            PRIVATE -fanalyzer)
endif()

add_test(NAME TestBasic
        COMMAND TestBasic)

add_test(NAME TestTLS
        COMMAND TestTLS)
