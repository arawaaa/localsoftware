add_library(fileserver)
target_sources(fileserver
    PUBLIC
        fileserver.cpp
)

target_link_libraries(fileserver Boost::boost Boost::json common)
target_include_directories(fileserver PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../)
