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

# The gpgconf parsers: GpgConfParse.cpp and GpgInfo.cpp carry no SDK symbol.
add_executable(gf_mod_gpg_info_test
  GpgConfParseTest.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../GpgConfParse.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../GpgInfo.cpp)

target_include_directories(gf_mod_gpg_info_test PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/..")

target_link_libraries(gf_mod_gpg_info_test PRIVATE
  GTest::gtest GTest::gtest_main Qt::Core)

set_target_properties(gf_mod_gpg_info_test PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${GPGFRONTEND_MODULE_TEST_OUTPUT_DIR}")
gf_register_module_test(gf_mod_gpg_info_test)
