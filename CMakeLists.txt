cmake_minimum_required(VERSION 3.16)
project(GameEngine VERSION 2.1 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

# ============ 路径定义 ============
set(ENGINE_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(LIBS_ROOT ${ENGINE_ROOT}/libs)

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
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
        "${ENGINE_ROOT}/src/*.cpp"
        "${ENGINE_ROOT}/src/*.c"
)

# ============ 创建引擎库 ============
add_library(${PROJECT_NAME} STATIC ${ENGINE_SOURCES})
add_library(GameEngine::GameEngine ALIAS ${PROJECT_NAME})



# ============ 设置包含目录 ============
target_include_directories(${PROJECT_NAME} PUBLIC
        # 引擎头文件（对外暴露）
        ${ENGINE_ROOT}/include
        # 引擎内部头文件
        ${ENGINE_ROOT}/src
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
        $<$<CONFIG:Debug>:ENGINE_DEBUG>
)

# ============ 安装规则（可选） ============
install(TARGETS ${PROJECT_NAME}
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
)
install(DIRECTORY ${ENGINE_ROOT}/include/
        DESTINATION include/Engine
)

if(BUILD_TESTING)
    add_executable(EngineTests tests/EngineTests.cpp)
    target_include_directories(EngineTests PRIVATE
            ${ENGINE_ROOT}/include
            ${ENGINE_ROOT}/src
    )
    target_link_libraries(EngineTests PRIVATE ${PROJECT_NAME})
    if(MINGW)
        target_link_options(EngineTests PRIVATE -static)
        add_custom_command(TARGET EngineTests POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:raylib>" "$<TARGET_FILE_DIR:EngineTests>"
                VERBATIM)
    endif()
    add_test(NAME engine COMMAND EngineTests)
endif()

message(STATUS "  Engine: ${PROJECT_NAME} configured")
