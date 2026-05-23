cmake_minimum_required(VERSION 3.20)
project(DroneMessaging CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


find_package(Boost 1.74 REQUIRED COMPONENTS system thread)

find_package(Threads REQUIRED)


if(WIN32)
    set(WINSOCK_LIBS ws2_32 mswsock)
else()
    set(WINSOCK_LIBS "")
endif()

add_executable(drone_server
        drone_project/server/main.cpp
)

target_include_directories(drone_server PRIVATE ${Boost_INCLUDE_DIRS})

target_link_libraries(drone_server
        PRIVATE
        Boost::system
        Boost::thread
        Threads::Threads
        ${WINSOCK_LIBS}
)

add_executable(drone_client
        drone_project/client/main.cpp
)

target_include_directories(drone_client PRIVATE ${Boost_INCLUDE_DIRS})

target_link_libraries(drone_client
        PRIVATE
        Boost::system
        Boost::thread
        Threads::Threads
        ${WINSOCK_LIBS}
)
