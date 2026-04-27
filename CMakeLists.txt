cmake_minimum_required(VERSION 3.14)
project(ShoppingApp)

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)

#fetch standalone ASIO
FetchContent_Declare(
  asio
  URL https://github.com/chriskohlhoff/asio/archive/refs/tags/asio-1-28-0.tar.gz
)
FetchContent_Populate(asio)

#fetch Crow v1.2.0
FetchContent_Declare(
  crow
  URL https://github.com/CrowCpp/Crow/archive/refs/tags/v1.2.0.tar.gz
)
FetchContent_Populate(crow)

add_executable(ShoppingApp src/main.cpp)

target_include_directories(ShoppingApp PRIVATE 
  ${asio_SOURCE_DIR}/asio/include
  ${crow_SOURCE_DIR}/include
)

target_compile_definitions(ShoppingApp PRIVATE CROW_ENABLE_STANDALONE_ASIO ASIO_STANDALONE _WIN32_WINNT=0x0601)

if(WIN32)
    target_link_libraries(ShoppingApp PRIVATE ws2_32 wsock32)
else()
    target_link_libraries(ShoppingApp PRIVATE pthread)
endif()

#automatically copy templates and static folders to the build directory
add_custom_command(TARGET ShoppingApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/templates"
    "$<TARGET_FILE_DIR:ShoppingApp>/templates"
)
add_custom_command(TARGET ShoppingApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/static"
    "$<TARGET_FILE_DIR:ShoppingApp>/static"
)
