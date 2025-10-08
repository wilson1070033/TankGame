cmake_minimum_required(VERSION 3.10)
project(TankGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows Socket 庫
if(WIN32)
    set(SOCKET_LIBS ws2_32)
endif()

# 伺服器執行檔
add_executable(server
    server.cpp
    tcp_socket.cpp
    game_engine.cpp
    game_map.cpp
)

target_link_libraries(server ${SOCKET_LIBS})

# 客戶端1執行檔
add_executable(client1
    client.cpp
    tcp_socket.cpp
    game_map.cpp
)

target_link_libraries(client1 ${SOCKET_LIBS})

# 客戶端2執行檔
add_executable(client2
        client.cpp
        tcp_socket.cpp
        game_map.cpp
)

target_link_libraries(client2 ${SOCKET_LIBS})

# 設定輸出目錄
set_target_properties(server client1 client2 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)