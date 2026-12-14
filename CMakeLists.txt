cmake_minimum_required(VERSION 3.25)
project(Feather2D VERSION 2.4 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

# ============ 路径定义 ============
set(FEATHER2D_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(LIBS_ROOT ${FEATHER2D_ROOT}/libs)

# ============ 第三方库：raylib ============
set(RAYLIB_PATH "${LIBS_ROOT}/raylib")
if(MINGW)
    # 使用配套的导入库，直接链接 DLL 会使 PlaySound 和 CloseWindow 被 Win32 同名符号抢占。
    add_library(raylib SHARED IMPORTED GLOBAL)
    set_target_properties(raylib PROPERTIES
            IMPORTED_IMPLIB "${RAYLIB_PATH}/lib/raylibdll_d.lib"
            IMPORTED_LOCATION "${RAYLIB_PATH}/lib/raylib.dll"
            INTERFACE_COMPILE_DEFINITIONS USE_LIBTYPE_SHARED
    )
else()
    add_library(raylib STATIC IMPORTED)
    set_target_properties(raylib PROPERTIES
            IMPORTED_LOCATION "${RAYLIB_PATH}/lib/raylib.lib"
    )
endif()



# ============ 第三方库：cjson ============
set(CJSON_PATH "${LIBS_ROOT}/cjson")
file(GLOB_RECURSE CJSON_SOURCES CONFIGURE_DEPENDS "${CJSON_PATH}/src/*.c")
add_library(cjson STATIC ${CJSON_SOURCES})
target_include_directories(cjson PUBLIC
        ${CJSON_PATH}/include
)



# ============ 收集引擎源文件 ============
file(GLOB_RECURSE FEATHER2D_SOURCES CONFIGURE_DEPENDS
        "${FEATHER2D_ROOT}/src/*.cpp"
        "${FEATHER2D_ROOT}/src/*.c"
)

# ============ 创建引擎库 ============
add_library(${PROJECT_NAME} STATIC ${FEATHER2D_SOURCES})
add_library(Feather2D::Feather2D ALIAS ${PROJECT_NAME})



# ============ 设置包含目录 ============
target_include_directories(${PROJECT_NAME} PUBLIC
        # 引擎头文件（对外暴露）
        ${FEATHER2D_ROOT}/include
        # 引擎内部头文件
        ${FEATHER2D_ROOT}/src
        # 第三方库头文件
        ${RAYLIB_PATH}/include
        ${CJSON_PATH}/include
)

# ============ 链接第三方库 ============
find_package(Threads REQUIRED)
target_link_libraries(${PROJECT_NAME} PUBLIC
        Threads::Threads
        raylib
        cjson
)

# ============ 平台特定链接 ============
if(WIN32 AND NOT MINGW)
    target_link_libraries(${PROJECT_NAME} PUBLIC
            winmm gdi32 opengl32
    )
elseif(APPLE)
    target_link_libraries(${PROJECT_NAME} PUBLIC OpenGL GL)
elseif(UNIX)
    target_link_libraries(${PROJECT_NAME} PUBLIC GL m pthread dl)
endif()

# ============ 编译定义 ============
target_compile_definitions(${PROJECT_NAME} PUBLIC
        $<$<CONFIG:Debug>:FEATHER2D_DEBUG>
)

# C++26 reflection is currently available in GCC 16+ behind -freflection.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(${PROJECT_NAME} PUBLIC -freflection)
else()
    message(WARNING
            "Feather2D uses C++26 reflection (-freflection). "
            "The current compiler may not support it; GCC 16+ is recommended.")
endif()

# ============ 安装规则（可选） ============
install(TARGETS ${PROJECT_NAME}
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
)
install(DIRECTORY ${FEATHER2D_ROOT}/include/
        DESTINATION include/Feather2D
)

if(BUILD_TESTING)
    add_executable(Feather2DTests tests/Feather2DTests.cpp)
    target_include_directories(Feather2DTests PRIVATE
            ${FEATHER2D_ROOT}/include
            ${FEATHER2D_ROOT}/src
    )
    target_link_libraries(Feather2DTests PRIVATE ${PROJECT_NAME})
    if(MINGW)
        target_link_options(Feather2DTests PRIVATE -static)
        add_custom_command(TARGET Feather2DTests POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:raylib>" "$<TARGET_FILE_DIR:Feather2DTests>"
                VERBATIM)
    endif()
    add_test(NAME feather2d COMMAND Feather2DTests)
endif()

message(STATUS "  Feather2D: ${PROJECT_NAME} configured")
