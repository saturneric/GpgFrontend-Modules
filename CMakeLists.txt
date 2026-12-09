# Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
#
# This file is part of GpgFrontend.
#
# GpgFrontend is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# GpgFrontend is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
#
# The initial version of the source code is inherited from
# the gpg4usb project, which is under GPL-3.0-or-later.
#
# All the source code of GpgFrontend was modified and released by
# Saturneric <eric@bktus.com> starting on May 12, 2021.
#
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.16)

# define project
project(GpgFrontendModules
  VERSION ${CMAKE_PROJECT_VERSION}
  DESCRIPTION "Modules of GpgFrontend"
  HOMEPAGE_URL "https://gpgfrontend.bktus.com"
  LANGUAGES CXX)

# includes
include(GenerateExportHeader)

# The C++ standard is the top-level project's, and gf_add_module() requires
# C++17 of every module target itself.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# CMake
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Opt-in unit tests for modules. Declared here rather than inside a single
# module so every module can hang a test target off the one switch.
option(GPGFRONTEND_MODULES_BUILD_TESTS "Build unit tests for modules" OFF)

# Found once for every module's tests. Asked for explicitly, so a missing
# GoogleTest stops the configure rather than leaving the tests out quietly.
if(GPGFRONTEND_MODULES_BUILD_TESTS AND NOT TARGET GTest::gtest)
  find_package(GTest REQUIRED)
endif()

# The QtWebEngine HTML renderer (m_web_engine). Off by default: it brings
# Chromium into the package, and without it an HTML message is shown as its
# source, as it always was. On, it requires Qt WebEngine.
option(GPGFRONTEND_MODULES_WEB_ENGINE
  "Build the QtWebEngine renderer for HTML views" OFF)

# show build arguments
message(STATUS "GpgFrontend Modules Source Path: ${CMAKE_SOURCE_DIR}")
message(STATUS "GpgFrontend Modules Runtime Path: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")

set(SDK_INCLUDE_PATH "${CMAKE_SOURCE_DIR}/src/sdk")

message(STATUS "GpgFrontend Modules SDK Headers Path: ${SDK_INCLUDE_PATH} ")

# The module author surface now lives with the runtime that implements it
# (src/mod_rt/include), and gf_add_module() puts it on the path by
# linking gf_module_runtime. Only the SDK headers are still needed here.
#
# Nothing else from the Host is put on a module's path: no GnuPG headers and
# no library directory. A module links gf_sdk and gf_module_runtime, which
# carry their own include interface, and nothing else from this tree.
include_directories(
  ${SDK_INCLUDE_PATH}
)

# Each module's own output directory is set per target by gf_add_module(), to
# modules/<key>/native, because the directory a module owns is derived from the
# identity it signs rather than from where it sits in the source tree.
#
# There is deliberately no global redirect into the namespace root here. There
# was one, and because every module target pins its own output anyway, the only
# thing it still governed was the module TEST executables -- which therefore
# landed inside `artifacts/modules/`, the directory module discovery walks and
# the release gates refuse strays in. Four of them were sitting there.
#
# Test and fuzz binaries are build tools. They get their own directory, outside
# any namespace, and they are never installed.
set(GPGFRONTEND_MODULE_TEST_OUTPUT_DIR "${CMAKE_BINARY_DIR}/test-bin")

message(STATUS "GpgFrontend Module Namespace Root: ${GPGFRONTEND_MODULE_NAMESPACE_ROOT}")
message(STATUS "GpgFrontend Module Test Output Path: ${GPGFRONTEND_MODULE_TEST_OUTPUT_DIR}")

# Introduce Qt
# Minimum supported Qt version: 6.5 (LTS), same as the host
find_package(Qt6 6.5 COMPONENTS Core Widgets Network LinguistTools Concurrent REQUIRED)

# Qt configuration
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include(GNUInstallDirs)

# The install directories are NOT redirected here.
#
# They were, to `lib/gpgfrontend/modules`, back when modules installed flat.
# gf_add_module() now derives each module's own namespace from the identity it
# signs, building that path from CMAKE_INSTALL_LIBDIR itself -- so redirecting
# the variable as well produced `lib/gpgfrontend/modules/gpgfrontend/modules/`.
# The DATAROOTDIR line was worse: it derived from the already-modified LIBDIR,
# so it nested the same suffix twice more.
#
# Nothing under modules/ calls install() directly; the only install rules for a
# module are the two in gf_add_module().

# source code
add_subdirectory(src)
