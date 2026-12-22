cmake_minimum_required(VERSION 3.18)

if(SDL_FLAVOR STREQUAL "VC")
    set(hash 8793a153c7eba93b1eb8022fd2356383ec446b2584e43724a72ef68d682813ab)
elseif(SDL_FLAVOR STREQUAL "mingw")
    set(hash 141276f311682d33dbf1e24479230ad84e29ad9a9fa6db96c67ccff9951f22e3)
else()
    message(FATAL_ERROR "Set SDL_FLAVOR to VC or mingw")
endif()

set(version 3.4.12)
set(name "SDL3-devel-${version}-${SDL_FLAVOR}.zip")
set(dir "${CMAKE_CURRENT_BINARY_DIR}/build/deps/${SDL_FLAVOR}")
set(archive "${dir}/${name}")
file(MAKE_DIRECTORY "${dir}")
file(DOWNLOAD "https://github.com/libsdl-org/SDL/releases/download/release-${version}/${name}"
    "${archive}" TLS_VERIFY ON EXPECTED_HASH "SHA256=${hash}" SHOW_PROGRESS)
file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${dir}")
message(STATUS "SDL3 package extracted to ${dir}/SDL3-${version}")
