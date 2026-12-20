## Copyright (C) 2024-2026 LH_Mouse <lh_mouse@126.com>
##
## Permission to use, copy, modify, and/or distribute this
## software for any purpose with or without fee is hereby granted.
##
## THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
## WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
## WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL
## THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR
## CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
## LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT,
## NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
## CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

project('k32',
        'cpp',
        version: '0.0.internal',
        license: 'BSD-3-Clause',
        default_options: [ 'cpp_std=c++17', 'warning_level=2' ],
        meson_version: '>= 1.10.0')

#===========================================================
# Configuration
#===========================================================

cxx = meson.get_compiler('cpp')
cxx_is_i386 = cxx.has_define('__i386__')
cxx_is_amd64 = cxx.has_define('__amd64__')

add_project_arguments(
    '-D_FILE_OFFSET_BITS=64', '-D_POSIX_C_SOURCE=200809', '-D_XOPEN_SOURCE=700',
    '-fstack-protector-strong', '-fvisibility-inlines-hidden',
    '-fstrict-aliasing', '-fstrict-overflow', '-fmerge-all-constants',
    '-fno-rounding-math', '-fno-math-errno', '-fno-trapping-math',
    '-fno-semantic-interposition', '-fno-plt',
    '-fno-omit-frame-pointer', '-momit-leaf-frame-pointer',
    '-Werror=conversion', '-Werror=sign-compare', '-Werror=sign-conversion',
    '-Werror=write-strings', '-Werror=return-type', '-Werror=double-promotion',
    '-Werror=non-virtual-dtor',
    '-Wzero-as-null-pointer-constant', '-Wmissing-declarations', '-Wswitch-enum',
    '-Wmissing-field-initializers', '-Wshadow', '-Wunused-function',
    '-Wunused-label', '-Wunused-local-typedefs', '-Wunused-but-set-variable',
    '-Wunused-but-set-parameter',
    '-Wno-redundant-move', '-Wno-missing-braces',
    cxx.get_supported_arguments(
      '-masm=intel', '-msse4.2', '-fno-ident', '-fno-devirtualize-speculatively',
      '-fimplicit-constexpr', '-Wsuggest-attribute=noreturn', '-Wno-option-ignored',
      '-Wno-unused-command-line-argument', '-Wno-unqualified-std-cast-call',
      '-Wno-string-plus-int', '-Wno-bitwise-instead-of-logical'),
    language: 'cpp')

if get_option('enable-avx2') and (cxx_is_i386 or cxx_is_amd64)
  add_project_arguments('-mavx2', language: 'cpp')
endif

if get_option('enable-debug-checks')
  add_project_arguments('-D_GLIBCXX_DEBUG', '-D_LIBCPP_DEBUG', language: 'cpp')
endif

#===========================================================
# Dependencies
#===========================================================

dep_openssl = dependency('openssl')
dep_asteria = dependency('asteria')
dep_taxon = dependency('taxon')
dep_poseidon = dependency('poseidon')

add_project_dependencies(
    dep_openssl, dep_asteria, dep_taxon, dep_poseidon,
    language: 'cpp')

#===========================================================
# Commands
#===========================================================

run_target('run',
      env: { 'LD_LIBRARY_PATH': meson.current_build_dir()/'lib' },
      command: [ 'poseidon', meson.current_source_dir()/'etc/k32/' ])

run_target('gdb',
      env: { 'LD_LIBRARY_PATH': meson.current_build_dir()/'lib' },
      command: [ 'gdb', '-ex', 'handle SIGPIPE pass print nostop', '--args',
                 'poseidon', meson.current_source_dir()/'etc/k32/' ])

#===========================================================
# Modules
#===========================================================

libcommon = static_library('common',
      build_subdir: 'lib',
      cpp_pch: 'k32/xprecompiled.hpp',
      sources: [
        'k32/common/data/service_record.cpp',
        'k32/common/data/service_response.cpp',
        'k32/common/data/user_record.cpp',
        'k32/common/data/role_record.cpp',
        'k32/common/data/chat_message.cpp',
        'k32/common/data/chat_thread.cpp',
        'k32/common/fiber/service_future.cpp',
        'k32/common/fiber/http_future.cpp',
        'k32/common/static/service.cpp',
        'k32/common/static/http_requestor.cpp'
      ],
      pic: true,
      install: false)

shared_module('k32_agent',
      build_subdir: 'lib',
      cpp_pch: 'k32/xprecompiled.hpp',
      sources: [
        'k32/agent/globals.cpp',
        'k32/agent/static/user_service.cpp',
      ],
      link_with: libcommon,
      link_args: [ '-Wl,--no-undefined' ],
      install: true)

shared_module('k32_monitor',
      build_subdir: 'lib',
      cpp_pch: 'k32/xprecompiled.hpp',
      sources: [
        'k32/monitor/globals.cpp',
        'k32/monitor/static/role_service.cpp',
      ],
      link_with: libcommon,
      link_args: [ '-Wl,--no-undefined' ],
      install: true)

shared_module('k32_chat',
      build_subdir: 'lib',
      cpp_pch: 'k32/xprecompiled.hpp',
      sources: [
        'k32/chat/globals.cpp',
        'k32/chat/static/chat_service.cpp',
      ],
      link_with: libcommon,
      link_args: [ '-Wl,--no-undefined' ],
      install: true)

shared_module('k32_logic',
      build_subdir: 'lib',
      cpp_pch: 'k32/xprecompiled.hpp',
      sources: [
        'k32/logic/globals.cpp',
        'k32/logic/static/virtual_clock.cpp',
        'k32/logic/hydrated/role.cpp',
        'k32/logic/static/role_service.cpp',
      ],
      link_with: libcommon,
      link_args: [ '-Wl,--no-undefined' ],
      install: true)
