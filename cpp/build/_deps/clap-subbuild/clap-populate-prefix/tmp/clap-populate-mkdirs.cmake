# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-src")
  file(MAKE_DIRECTORY "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-src")
endif()
file(MAKE_DIRECTORY
  "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-build"
  "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-subbuild/clap-populate-prefix"
  "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-subbuild/clap-populate-prefix/tmp"
  "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-subbuild/clap-populate-prefix/src/clap-populate-stamp"
  "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-subbuild/clap-populate-prefix/src"
  "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-subbuild/clap-populate-prefix/src/clap-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-subbuild/clap-populate-prefix/src/clap-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-subbuild/clap-populate-prefix/src/clap-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
