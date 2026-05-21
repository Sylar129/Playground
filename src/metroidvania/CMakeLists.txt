project(metroidvania)

file(GLOB_RECURSE SOURCES "*.cpp")
add_executable(${PROJECT_NAME} ${SOURCES})
target_link_libraries(${PROJECT_NAME} PRIVATE ExternalLibrary)

# 每次构建后将关卡文件复制到可执行文件目录
# 运行时路径：levels/level1.txt（相对于可执行文件所在目录）
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/levels
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/levels
    COMMENT "Copying level files to build output")
