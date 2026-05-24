cmake_minimum_required(VERSION 3.18)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(coralsense)

# C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
qt_standard_project_setup()

# Enable MOC for Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# LibTorch
set(CMAKE_PREFIX_PATH libtorch)
find_package(Torch REQUIRED)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${TORCH_CXX_FLAGS}")

# ========== MAIN APPLICATION ONLY ==========
qt_add_executable(${PROJECT_NAME}
    src/main.cpp
    src/mainwindow.cpp
    src/models/imagedataset.cpp
    src/models/modelinference.cpp
    src/widgets/imagecard.cpp
    src/widgets/labeldialog.cpp
    src/widgets/patchview.cpp
    src/widgets/imageviewer.cpp
)

target_sources(${PROJECT_NAME} PRIVATE
    src/mainwindow.h
    src/colors.h
    src/models/imageitem.h
    src/models/imagedataset.h
    src/models/modelinference.h
    src/widgets/imagecard.h
    src/widgets/labeldialog.h
    src/widgets/patchview.h
    src/widgets/imageviewer.h
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    ${TORCH_LIBRARIES}
)

# Copy bundled model to build directory
set(BUNDLED_MODEL "${CMAKE_SOURCE_DIR}/models/coral_model.pt")
if(EXISTS ${BUNDLED_MODEL})
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy ${BUNDLED_MODEL} $<TARGET_FILE_DIR:${PROJECT_NAME}>/coral_model.pt
    )
else()
    message(WARNING "Bundled model not found at ${BUNDLED_MODEL}")
endif()
