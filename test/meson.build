test_deps = [ project_dep ]
test_opts = []
test_cpp_args = ['-D_WIN32_WINNT=0x0601']  # silence warning
if cpp_compiler.get_id() != 'emscripten'
    test_opts += [ 'cpp_std=c++11' ]  # minimum required version for test
endif
if host_machine.system() != 'windows'
    test_opts += [ 'b_sanitize=address,undefined' ]
endif
if cpp_compiler.get_argument_syntax() == 'msvc'
    test_cpp_args += [ '/bigobj' ]
endif

test(
    'test_basic',
    executable(
        'TestBasic',
        files('test_basic.cpp'),
        dependencies: test_deps,
        install: false,
        override_options: test_opts,
        cpp_args: test_cpp_args,
    )
)

if with_ssl
    openssl = find_program('openssl', required : true)
    good_cert = custom_target(
        'cert.pem',
        output : [ 'cert.pem', 'key.pem' ],
        command : [
            openssl, 'req', '-nodes', '-x509', '-days', '3650', '-sha256', '-newkey', 'rsa:3072',
            '-out', 'cert.pem', '-keyout', 'key.pem',
            '-subj', '/CN=localhost', '-addext', 'subjectAltName=DNS:localhost',
        ],
    )
    good_cert_dep = declare_dependency(sources : good_cert)

    bad_cert = custom_target(
        'bad-cert.pem',
        output : [ 'bad-cert.pem', 'bad-key.pem' ],
        command : [
            openssl, 'req', '-nodes', '-x509', '-days', '3650', '-sha256', '-newkey', 'rsa:3072',
            '-out', 'bad-cert.pem', '-keyout', 'bad-key.pem',
            '-subj', '/CN=example.com', '-addext', 'subjectAltName=DNS:example.com',
        ],
    )
    bad_cert_dep = declare_dependency(sources : bad_cert)

    test(
        'test_tls',
        executable('TestTLS',
            files('test_tls.cpp'),
            dependencies: [ test_deps, good_cert_dep, bad_cert_dep ],
            install: false,
            override_options: test_opts,
            cpp_args: test_cpp_args,
        )
    )
endif
