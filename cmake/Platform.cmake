# Per platform link requirements. Windows and macOS only need what is listed
# here, the C++ code itself is platform neutral apart from utils/FileUtils.cpp.
function(overloadedLinkPlatformLibraries target)
    if(NOT WIN32)
        find_package(Threads REQUIRED)
        target_link_libraries(${target} PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
    endif()
    if(UNIX AND NOT APPLE)
        target_link_libraries(${target} PRIVATE m)
    endif()
endfunction()
