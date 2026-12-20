add_subdirectory(logging)
add_subdirectory(alloc)
add_subdirectory(common)
add_subdirectory(file_server)
add_subdirectory(aio_landing)

add_executable(localsoftware localsoftware.cpp start_servers.cpp logger.cpp RE_runner.cpp)

if(LOCAL)
    target_compile_definitions(localsoftware PUBLIC ISLOCAL)
endif()

target_link_libraries(localsoftware Boost::boost common landing logging alloc)
