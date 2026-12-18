if(NOT DEFINED NLUTILS_GLAD_INCLUDE_DIR)
    set(NLUTILS_GLAD_INCLUDE_DIR "internal")
endif()
if(NOT DEFINED NLUTILS_NUKLEAR_INCLUDE_DIR)
    set(NLUTILS_NUKLEAR_INCLUDE_DIR "internal")
endif()
if(NOT DEFINED NLUTILS_PUGIXML_INCLUDE_DIR)
    set(NLUTILS_PUGIXML_INCLUDE_DIR "internal")
endif()
if(NOT DEFINED NLUTILS_GLM_INCLUDE_DIR)
    set(NLUTILS_GLM_INCLUDE_DIR "internal")
endif()
if(NOT DEFINED NLUTILS_STB_INCLUDE_DIR)
    set(NLUTILS_STB_INCLUDE_DIR "internal")
endif()
if(NOT DEFINED NLUTILS_REPLXX_INCLUDE_DIR)
    set(NLUTILS_REPLXX_INCLUDE_DIR "internal")
endif()
if(NOT DEFINED NLUTILS_GLFW_INCLUDE_DIR)
    set(NLUTILS_GLFW_INCLUDE_DIR "internal")
endif()


add_library(NLUtils 
    src/Logger.cpp
    src/Timer.cpp
    src/TextUtils.cpp
    src/Cmd.cpp
)

target_include_directories(NLUtils PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(NLUtils PUBLIC $<$<CONFIG:Debug>:NL_DEBUG>)

if(NLUTILS_REPLXX_INCLUDE_DIR STREQUAL "internal")
    add_subdirectory(libs/replxx-0.0.4 ${CMAKE_CURRENT_BINARY_DIR}/replxx_build)
    target_include_directories(NLUtils PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/replxx-0.0.4/include
    )
else()
    target_include_directories(NLUtils PUBLIC
        ${NLUTILS_REPLXX_INCLUDE_DIR}
    )
    message(STATUS "Current replxx include dir: ${NLUTILS_REPLXX_INCLUDE_DIR}")
endif()


target_link_libraries(NLUtils PUBLIC
    replxx
)

if(BUILD_NLUTILS_ENDER_IO)
add_library(NLUtils-EnderIO
    src/EnderIO/Blocks.cpp
    src/EnderIO/IO.cpp
    src/EnderIO/Parsers.cpp
)

if(NLUTILS_PUGIXML_INCLUDE_DIR STREQUAL "internal")
    add_subdirectory(libs/pugixml ${CMAKE_CURRENT_BINARY_DIR}/pugixml_build)
    target_include_directories(NLUtils-EnderIO PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/pugixml/src
    )
else()
    target_include_directories(NLUtils-EnderIO PUBLIC
        ${NLUTILS_PUGIXML_INCLUDE_DIR}
    )
endif()

if(NLUTILS_GLM_INCLUDE_DIR STREQUAL "internal")
    add_subdirectory(libs/glm-1.0.3/glm ${CMAKE_CURRENT_BINARY_DIR}/glm_build)
    target_include_directories(NLUtils-EnderIO PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/glm-1.0.3/glm) 
else()
    target_include_directories(NLUtils-EnderIO PUBLIC ${NLUTILS_GLM_INCLUDE_DIR}) 
    message(STATUS "Current GLM include dir: ${NLUTILS_GLM_INCLUDE_DIR}")
endif()


target_include_directories(NLUtils-EnderIO PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/nlohmann
)


target_link_libraries(NLUtils-EnderIO PUBLIC
    glm::glm
    pugixml
    NLUtils
)
endif()

if(BUILD_NLUTILS_EXTRA)
if(BUILD_NLUTILS_ENDER_IO)
    add_library(NLUtils-Extra
        src/Extra/AssetUtils/DAELoader/Animations.cpp
        src/Extra/AssetUtils/DAELoader/Geometry.cpp
        src/Extra/AssetUtils/DAELoader/Materials.cpp
        src/Extra/AssetUtils/DAELoader/Utils.cpp
        src/Extra/AssetUtils/DAELoader/Base.cpp
        src/Extra/AssetUtils/Base.cpp
        src/Extra/AssetUtils/Mesh.cpp
        src/Extra/AssetUtils/Shader.cpp
        src/Extra/AssetUtils/Texture.cpp
    )
    if(NLUTILS_GLAD_INCLUDE_DIR STREQUAL "internal")
        add_library(glad ${CMAKE_CURRENT_SOURCE_DIR}/libs/glad/glad.c)
        target_include_directories(NLUtils-Extra PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/glad) 
    else()
        target_include_directories(NLUtils-Extra PUBLIC ${NLUTILS_GLAD_INCLUDE_DIR})
        message(STATUS "Current GLAD include dir: ${NLUTILS_GLAD_INCLUDE_DIR}") 
    endif()


    if(NLUTILS_NUKLEAR_INCLUDE_DIR STREQUAL "internal")
        add_library(Nuklear ${CMAKE_CURRENT_SOURCE_DIR}/libs/nuklear/Nuklear.c)
        target_include_directories(NLUtils-Extra PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/nuklear) 
    else()
        target_include_directories(NLUtils-Extra PUBLIC ${NLUTILS_NUKLEAR_INCLUDE_DIR}) 
        message(STATUS "Current Nuklear include dir: ${NLUTILS_NUKLEAR_INCLUDE_DIR}")
    endif()

    if(NLUTILS_STB_INCLUDE_DIR STREQUAL "internal")
        target_include_directories(NLUtils-Extra PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/stb) 
    else()
        target_include_directories(NLUtils-Extra PUBLIC ${NLUTILS_STB_INCLUDE_DIR})
        message(STATUS "Current STB include dir: ${NLUTILS_STB_INCLUDE_DIR}") 
    endif()

    if(NLUTILS_PUGIXML_INCLUDE_DIR STREQUAL "internal")
        target_include_directories(NLUtils-Extra PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/pugixml/src) 
    else()
        target_include_directories(NLUtils-Extra PUBLIC ${NLUTILS_PUGIXML_INCLUDE_DIR})
        message(STATUS "Current PUGIXML include dir: ${NLUTILS_PUGIXML_INCLUDE_DIR}") 
    endif()


    target_link_libraries(NLUtils-Extra PUBLIC
        NLUtils
        Nuklear
        NLUtils-EnderIO
    )
    target_link_libraries(NLUtils-Extra PRIVATE
        glad
    )

else()
    message(FATAL_ERROR "Invalid configuration") 
endif()

endif()

if(BUILD_NLUTILS_NLGTOOLKIT)
    if(BUILD_NLUTILS_EXTRA)
    if(BUILD_NLUTILS_ENDER_IO)
    add_library(NLUtils-NLGToolkit
        src/NLGToolkit/NKGLImplementation.cpp
        src/NLGToolkit/Toolkit.cpp
        src/NLGToolkit/StyleManager.cpp

        src/NLGToolkit/Widgets.cpp
        src/NLGToolkit/Widgets/Button.cpp
        src/NLGToolkit/Widgets/Checkbox.cpp
        src/NLGToolkit/Widgets/Custom.cpp
        src/NLGToolkit/Widgets/Entry.cpp
        src/NLGToolkit/Widgets/Image.cpp 
        src/NLGToolkit/Widgets/Label.cpp 
        src/NLGToolkit/Widgets/Layout.cpp 
        src/NLGToolkit/Widgets/Progress.cpp
        src/NLGToolkit/Widgets/Property.cpp 
        src/NLGToolkit/Widgets/Slider.cpp
        src/NLGToolkit/Widgets/SubLayouts.cpp 
        src/NLGToolkit/Widgets/Text.cpp 
        src/NLGToolkit/Widgets/Value.cpp
        src/NLGToolkit/Widgets/Window.cpp
        src/NLGToolkit/Widgets/Knob.cpp
        src/NLGToolkit/Widgets/Combobox.cpp
        src/NLGToolkit/Widgets/ColorPicker.cpp
        src/NLGToolkit/Widgets/AbstractParamList.cpp
    )

    if(NLUTILS_GLM_INCLUDE_DIR STREQUAL "internal")
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/glm-1.0.3/glm) 
    else()
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${NLUTILS_GLM_INCLUDE_DIR}) 
        message(STATUS "Current GLM include dir: ${NLUTILS_GLM_INCLUDE_DIR}")
    endif()

    if(NLUTILS_GLAD_INCLUDE_DIR STREQUAL "internal")
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/glad) 
    else()
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${NLUTILS_GLAD_INCLUDE_DIR})
        message(STATUS "Current GLAD include dir: ${NLUTILS_GLAD_INCLUDE_DIR}") 
    endif()

    if(NLUTILS_NUKLEAR_INCLUDE_DIR STREQUAL "internal")
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/nuklear) 
    else()
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${NLUTILS_NUKLEAR_INCLUDE_DIR}) 
        message(STATUS "Current Nuklear include dir: ${NLUTILS_NUKLEAR_INCLUDE_DIR}")
    endif()

    if(NLUTILS_PUGIXML_INCLUDE_DIR STREQUAL "internal")
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/pugixml/src) 
    else()
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${NLUTILS_PUGIXML_INCLUDE_DIR})
        message(STATUS "Current PUGIXML include dir: ${NLUTILS_PUGIXML_INCLUDE_DIR}") 
    endif()

    if(NLUTILS_GLFW_INCLUDE_DIR STREQUAL "internal")
        set(GLFW_BUILD_WAYLAND ON CACHE INTERNAL "")
        set(GLFW_BUILD_X11 ON CACHE INTERNAL "")
        set(GLFW_BUILD_EXAMPLES OFF CACHE INTERNAL "")
        set(GLFW_BUILD_TESTS OFF CACHE INTERNAL "")
        set(GLFW_BUILD_DOCS OFF CACHE INTERNAL "")
        set(GLFW_INSTALL OFF CACHE INTERNAL "")
        add_subdirectory(libs/glfw-nor ${CMAKE_CURRENT_BINARY_DIR}/glfw_build)
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/glfw-nor/include) 
    else()
        target_include_directories(NLUtils-NLGToolkit PUBLIC ${NLUTILS_GLFW_INCLUDE_DIR})
        message(STATUS "Current PUGIXML include dir: ${NLUTILS_GLFW_INCLUDE_DIR}") 
    endif()

    target_link_libraries(NLUtils-NLGToolkit PUBLIC
        NLUtils-Extra
        glfw
    )
    target_link_libraries(NLUtils-NLGToolkit PRIVATE
        glad
    )
    else()
    message(FATAL_ERROR "Invalid configuration") 
    endif()
    else()
    message(FATAL_ERROR "Invalid configuration")
    endif()
endif()