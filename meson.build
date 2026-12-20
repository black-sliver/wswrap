project(
    'wswrap',
    'cpp',
    version : '1.4.0',
)
project_description = 'Wrapper around zaphoyd/websocketpp and black-sliver/wsjs that allows easy websocket client use.'

cpp_compiler = meson.get_compiler('cpp')

# Build options
# This is completely over-engineered to make your life easier.
use_asio_standalone = get_option('asio_standalone').enabled()
use_websocketpp = cpp_compiler.get_id() != 'emscripten'  # TODO: check target instead
fetch_asio = get_option('fetch_asio').enabled()
fetch_websocketpp = get_option('fetch_websocketpp').enabled()  # TODO: implement this
if (use_asio_standalone)
    add_project_arguments('-DASIO_STANDALONE', language : 'cpp')
endif
if (use_websocketpp)
    # always use std::thread - detection does not always work
    add_project_arguments('-D_WEBSOCKETPP_CPP11_THREAD_', language : 'cpp')
endif

# Files
project_headers = [
    'include/wswrap.hpp',
    'include/wswrap_websocketpp.hpp',
    'include/wswrap_wsjs.hpp',
]

public_headers = include_directories('include')

# Dependencies
deps = []
if (use_asio_standalone and fetch_asio)
    asio_proj = subproject('asio')
    deps += [asio_proj.get_variable('asio_dep')]
    # NOTE: if fetch_asio is false, we expect the parent project to set up the include dirs.
endif

if (use_websocketpp and fetch_websocketpp)
    websocketpp_proj = subproject('websocketpp')
    deps += [websocketpp_proj.get_variable('websocketpp_dep')]
endif

if cpp_compiler.get_id() == 'emscripten'
    deps += [cpp_compiler.find_library('embind', required : true)]
    with_ssl = true
    with_compression = true
else
    openssl_dep = dependency('openssl', required : get_option('ssl'))
    with_ssl = openssl_dep.found()
    z_dep = dependency('zlib', required : get_option('compression'))
    with_compression = z_dep.found()

    if with_ssl
        deps += [openssl_dep]
        if host_machine.system() == 'windows'
            deps += [cpp_compiler.find_library('crypt32', required : true)]
        endif
        if openssl_dep.version() >= '4.0.0'
            if fetch_asio
                add_project_arguments('-DASIO_SSL_RFC2818_VERIFICATION_HPP', language : 'cpp')
            else
                # parent project needs to decide how to fix the compilation errors, if any
                message('If rfc28218_verification.ipp errors out, define ASIO_SSL_RFC2818_VERIFICATION_HPP to skip it')
            endif
        endif
    else
        add_project_arguments('-DWSWRAP_NO_SSL', language : 'cpp')
    endif

    if with_compression
        deps += [z_dep]
    else
        add_project_arguments('-DWSWRAP_NO_COMPRESSION', language : 'cpp')
    endif
endif

if host_machine.system() == 'windows'
    deps += [
        cpp_compiler.find_library('wsock32', required : true),
        cpp_compiler.find_library('ws2_32', required : true),
    ]
endif

# Export as meson subproject/dependency
project_dep = declare_dependency(
    include_directories : public_headers,
    dependencies : deps,
)
set_variable(meson.project_name() + '_dep', project_dep)

# Install
if cpp_compiler.get_id() != 'emscripten'  # wsjs impl is currently not installable
    install_headers(project_headers)
    pkg_mod = import('pkgconfig')
    pkg_mod.generate(
        name : meson.project_name(),
        filebase : meson.project_name(),
        description : project_description,
    )
endif

# Tests
if not meson.is_subproject()
    subdir('test')
endif
