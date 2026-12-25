cmake_minimum_required(VERSION 3.22)
project(FpsClient LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -include stdlib.h")

include(FetchContent)
FetchContent_Declare(preloader
  GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
  GIT_TAG 0.2.2)
FetchContent_MakeAvailable(preloader)

add_library(fpsclient SHARED main.cpp)
target_link_libraries(fpsclient PRIVATE preloader EGL GLESv2 dl)
