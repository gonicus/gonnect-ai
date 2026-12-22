cmake_minimum_required(VERSION 3.21)

project(gonnect-ai VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GONNECT_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/gonnect")
set(GONNECT_AI_INTERFACES_DIR "${GONNECT_SOURCE_DIR}/src/ai")
if(NOT EXISTS "${GONNECT_AI_INTERFACES_DIR}/IAiPlugin.h")
    message(FATAL_ERROR "AI plugin interfaces not found in ${GONNECT_AI_INTERFACES_DIR}. Submodules initialized?")
endif()

find_package(Qt6 REQUIRED COMPONENTS Core)
qt_standard_project_setup(REQUIRES 6.11)

set(SHERPA_ONNX_ROOT "${PROJECT_SOURCE_DIR}/external/sherpa-onnx" CACHE PATH
    "sherpa-onnx install prefix (scripts/build_sherpa.sh)")
find_path(SHERPA_ONNX_INCLUDE_DIR sherpa-onnx/c-api/cxx-api.h
    HINTS "${SHERPA_ONNX_ROOT}/include")
find_library(SHERPA_ONNX_CXX_LIBRARY sherpa-onnx-cxx-api HINTS "${SHERPA_ONNX_ROOT}/lib")
find_library(SHERPA_ONNX_C_LIBRARY sherpa-onnx-c-api HINTS "${SHERPA_ONNX_ROOT}/lib")

if(LINUX)
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

qt_add_plugin(gonnect-ai SHARED
    CLASS_NAME AiIntegration
    src/AiIntegration.h
    src/AiIntegration.cpp
    src/ModelLocator.h
    src/ModelLocator.cpp
    src/ModelCatalog.h
    src/ModelCatalog.cpp
    src/transcription/AsrEngine.h
    src/transcription/AsrEngine.cpp
    src/transcription/ModelSpec.h
    src/transcription/ModelSpec.cpp
    src/transcription/SherpaTranscriber.h
    src/transcription/SherpaTranscriber.cpp
    ${GONNECT_AI_INTERFACES_DIR}/IAiPlugin.h
    ${GONNECT_AI_INTERFACES_DIR}/ITranscriber.h)

target_include_directories(gonnect-ai SYSTEM PRIVATE ${SHERPA_ONNX_INCLUDE_DIR})
target_include_directories(gonnect-ai PRIVATE
    src
    src/transcription
    ${GONNECT_AI_INTERFACES_DIR})

target_compile_definitions(gonnect-ai PRIVATE
    QT_NO_KEYWORDS
    GONNECT_AI_VERSION="${PROJECT_VERSION}")

target_link_libraries(gonnect-ai PRIVATE Qt6::Core ${SHERPA_ONNX_CXX_LIBRARY} ${SHERPA_ONNX_C_LIBRARY} ${CMAKE_DL_LIBS})

set_target_properties(gonnect-ai PROPERTIES
    PREFIX "lib"
    INSTALL_RPATH "$ORIGIN")

include(GNUInstallDirs)
install(TARGETS gonnect-ai LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
