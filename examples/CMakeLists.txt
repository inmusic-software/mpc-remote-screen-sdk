# Builds the inMusic Remote Screen SDK examples against a released SDK.
#
#   cmake -S examples -B build -DREMOTE_SCREEN_SDK_DIR=<path to the SDK>
#   cmake --build build

cmake_minimum_required ( VERSION 3.20 )

if ( APPLE )
    set ( CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "" )
endif ()

project ( remote_screen_sdk_examples LANGUAGES C CXX )

get_filename_component ( _default_sdk "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE )
set ( REMOTE_SCREEN_SDK_DIR "${_default_sdk}" CACHE PATH "Root of the Remote Screen SDK" )

set ( CMAKE_CXX_STANDARD 17 )
set ( CMAKE_CXX_STANDARD_REQUIRED ON )

# Imported target for the SDK library.
add_library ( inmusic_remote_screen SHARED IMPORTED )
set_target_properties ( inmusic_remote_screen PROPERTIES
                        INTERFACE_INCLUDE_DIRECTORIES "${REMOTE_SCREEN_SDK_DIR}/include" )

if ( APPLE )
    set ( _lib_dir "${REMOTE_SCREEN_SDK_DIR}/lib/macos" )
    set_target_properties ( inmusic_remote_screen PROPERTIES
                            IMPORTED_LOCATION "${_lib_dir}/libinmusic_remote_screen.dylib" )
    set ( _runtime_files "${_lib_dir}/libinmusic_remote_screen.dylib"
                         "${_lib_dir}/libinmusic_remote_screen.2.dylib"
                         "${_lib_dir}/libusb-1.0.dylib" )
elseif ( WIN32 )
    set ( _lib_dir "${REMOTE_SCREEN_SDK_DIR}/lib/windows-x64" )
    set_target_properties ( inmusic_remote_screen PROPERTIES
                            IMPORTED_LOCATION "${_lib_dir}/inmusic_remote_screen.dll"
                            IMPORTED_IMPLIB "${_lib_dir}/inmusic_remote_screen.lib" )
    set ( _runtime_files "${_lib_dir}/inmusic_remote_screen.dll" "${_lib_dir}/libusb-1.0.dll" )
else ()
    message ( FATAL_ERROR "The Remote Screen SDK library supports macOS and Windows. "
                          "On other platforms, implement docs/protocol/protocol.md." )
endif ()

add_executable ( test_pattern c/test_pattern.c )
add_executable ( touch_paint cpp/touch_paint.cpp )

foreach ( _example test_pattern touch_paint )
    target_link_libraries ( ${_example} PRIVATE inmusic_remote_screen )
    if ( APPLE )
        set_target_properties ( ${_example} PROPERTIES BUILD_RPATH "@loader_path" )
    endif ()
    # Put the SDK libraries next to each example so it runs from the build folder.
    foreach ( _file ${_runtime_files} )
        add_custom_command ( TARGET ${_example} POST_BUILD
                             COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_file}"
                                     "$<TARGET_FILE_DIR:${_example}>" )
    endforeach ()
endforeach ()
