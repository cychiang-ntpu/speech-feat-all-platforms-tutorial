cmake_minimum_required(VERSION 3.15)

add_executable(speechfeat_example main.c)
target_link_libraries(speechfeat_example PRIVATE speechfeat)
