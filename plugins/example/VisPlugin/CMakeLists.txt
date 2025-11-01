# CloudCompare example for standard plugins

# REPLACE ALL 'ExamplePlugin' OCCURENCES BY YOUR PLUGIN NAME
# AND ADAPT THE CODE BELOW TO YOUR OWN NEEDS!

# Add an option to CMake to control whether we build this plugin or not
option(PLUGIN_EXAMPLE_STANDARD "VisPlugin" ON)

if(PLUGIN_EXAMPLE_STANDARD)
    project(VisPlugin)
    
    # 显式添加源文件
    set(SOURCES
        src/VisPlugin.cpp
        include/VisPlugin.h
    )
    
    AddPlugin(NAME ${PROJECT_NAME} TYPE "standard")
    
    # 添加源文件到目标
    target_sources(${PROJECT_NAME} PRIVATE ${SOURCES})
    
    # 添加头文件目录
    target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
endif()