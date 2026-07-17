# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

if(EXISTS "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitclone-lastrun.txt" AND EXISTS "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitinfo.txt" AND
  "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitclone-lastrun.txt" IS_NEWER_THAN "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitinfo.txt")
  message(VERBOSE
    "Avoiding repeated git clone, stamp file is up to date: "
    "'/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitclone-lastrun.txt'"
  )
  return()
endif()

# Even at VERBOSE level, we don't want to see the commands executed, but
# enabling them to be shown for DEBUG may be useful to help diagnose problems.
cmake_language(GET_MESSAGE_LOG_LEVEL active_log_level)
if(active_log_level MATCHES "DEBUG|TRACE")
  set(maybe_show_command COMMAND_ECHO STDOUT)
else()
  set(maybe_show_command "")
endif()

execute_process(
  COMMAND ${CMAKE_COMMAND} -E rm -rf "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-src"
  RESULT_VARIABLE error_code
  ${maybe_show_command}
)
if(error_code)
  message(FATAL_ERROR "Failed to remove directory: '/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-src'")
endif()

# try the clone 3 times in case there is an odd git clone issue
set(error_code 1)
set(number_of_tries 0)
while(error_code AND number_of_tries LESS 3)
  execute_process(
    COMMAND "/usr/bin/git"
            clone --no-checkout --config "advice.detachedHead=false" "https://github.com/free-audio/clap-helpers.git" "clap-helpers-src"
    WORKING_DIRECTORY "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps"
    RESULT_VARIABLE error_code
    ${maybe_show_command}
  )
  math(EXPR number_of_tries "${number_of_tries} + 1")
endwhile()
if(number_of_tries GREATER 1)
  message(NOTICE "Had to git clone more than once: ${number_of_tries} times.")
endif()
if(error_code)
  message(FATAL_ERROR "Failed to clone repository: 'https://github.com/free-audio/clap-helpers.git'")
endif()

execute_process(
  COMMAND "/usr/bin/git"
          checkout "a61bcdf0ecc2c8db1e80bfe8bf9cb7e8d9fd2bbc" --
  WORKING_DIRECTORY "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-src"
  RESULT_VARIABLE error_code
  ${maybe_show_command}
)
if(error_code)
  message(FATAL_ERROR "Failed to checkout tag: 'a61bcdf0ecc2c8db1e80bfe8bf9cb7e8d9fd2bbc'")
endif()

set(init_submodules TRUE)
if(init_submodules)
  execute_process(
    COMMAND "/usr/bin/git" 
            submodule update --recursive --init 
    WORKING_DIRECTORY "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-src"
    RESULT_VARIABLE error_code
    ${maybe_show_command}
  )
endif()
if(error_code)
  message(FATAL_ERROR "Failed to update submodules in: '/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-src'")
endif()

# Complete success, update the script-last-run stamp file:
#
execute_process(
  COMMAND ${CMAKE_COMMAND} -E copy "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitinfo.txt" "/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitclone-lastrun.txt"
  RESULT_VARIABLE error_code
  ${maybe_show_command}
)
if(error_code)
  message(FATAL_ERROR "Failed to copy script-last-run stamp file: '/Users/user1/CCRMA_CLAP/ccrma-clap-workshop-2026/tide_delay/cpp/build/_deps/clap-helpers-subbuild/clap-helpers-populate-prefix/src/clap-helpers-populate-stamp/clap-helpers-populate-gitclone-lastrun.txt'")
endif()
