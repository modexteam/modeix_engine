project(xrRender_R1_1)
set(XRR11_SRC_FILES)

# Files import
file(GLOB_RECURSE XRR11_SOURCE_ALL_FILES CONFIGURE_DEPENDS
    "*.cpp"
    "*.h"
)
file(GLOB_RECURSE XRR11_SOURCE_COMP_FILES CONFIGURE_DEPENDS
    "../xrRender/*.cpp"
    "../xrRender/*.h"
)
file(GLOB_RECURSE XRR11_SOURCE_INCL_FILES CONFIGURE_DEPENDS
    "../../Include/*.h"
)
file(GLOB_RECURSE XRR11_SOURCE_COMP_BLEND_FILES
    "../xrRender/Blender_*.cpp"
    "../xrRender/Blender_*.h"
)
file(GLOB_RECURSE XRR11_SOURCE_BLEND_FILES
    "Blender_*.cpp"
    "Blender_*.h"
)
file(GLOB_RECURSE XRR11_SOURCE_DX9_FILES CONFIGURE_DEPENDS
    "../xrRenderDX9/*.cpp"
    "../xrRenderDX9/*.h"
)
file(GLOB_RECURSE XRR11_SOURCE_LUA_FILES
    "../../xrEngine/ai_script_lua*.cpp"
    "../../xrEngine/ai_script_lua*.h"
)

# Source groups
source_group("render/src" FILES ${XRR11_SOURCE_ALL_FILES})
source_group("render/include" FILES ${XRR11_SOURCE_INCL_FILES})
source_group("layers" FILES ${XRR11_SOURCE_COMP_FILES})
source_group("general_dx9" FILES ${XRR11_SOURCE_DX9_FILES})
source_group("lua_ext" FILES ${XRR11_SOURCE_LUA_FILES})
source_group("blend" FILES ${XRR11_SOURCE_COMP_BLEND_FILES})
source_group("blend" FILES ${XRR11_SOURCE_BLEND_FILES})

# Apply list
list(APPEND XRR11_SRC_FILES ${XRR11_SOURCE_ALL_FILES})
list(APPEND XRR11_SRC_FILES ${XRR11_SOURCE_COMP_FILES})
list(APPEND XRR11_SRC_FILES ${XRR11_SOURCE_DX9_FILES})
list(APPEND XRR11_SRC_FILES ${XRR11_SOURCE_LUA_FILES})
list(APPEND XRR11_SRC_FILES ${XRR11_SOURCE_INCL_FILES})

# Remove unused files
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/r__pixel_calculator.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/R_sun.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/Light_Render_Direct_ComputeXFS.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/R_sun_support.cpp")

list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/light_smapvis.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/light_smapvis.h")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/light_vis.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/lights_render.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/r__blenders.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/R_calculate.cpp")
list(FILTER XRR11_SRC_FILES EXCLUDE REGEX "../xrRender/r__types.h")
# xrRender_R1_1 project
add_library(xrRender_R1_1 SHARED ${XRR11_SRC_FILES})
target_precompile_headers(xrRender_R1_1 PRIVATE "stdafx.h")

# Include directories
target_include_directories(xrRender_R1_1 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

# Project defines
target_compile_definitions(xrRender_R1_1 PRIVATE XRRENDER_R1_EXPORTS)
target_compile_definitions(xrRender_R1_1 PRIVATE _USRDLL)
target_compile_definitions(xrRender_R1_1 PRIVATE XRRENDER_R1_1)

# Linker list
target_link_libraries(xrRender_R1_1 PRIVATE xrAbstractions)
target_link_libraries(xrRender_R1_1 PRIVATE xrParticles)
target_link_libraries(xrRender_R1_1 PRIVATE "d3dcompiler.lib")
target_link_libraries(xrRender_R1_1 PRIVATE "d3d9.lib")

## DirectX SDK
target_include_directories(xrRender_R1_1 PUBLIC "${CMAKE_BINARY_DIR}/packages/directxtex_desktop_2019.2024.6.5.1/include/")
target_link_libraries(xrRender_R1_1 PUBLIC ${CMAKE_BINARY_DIR}/packages/directxtex_desktop_2019.2024.6.5.1/native/lib/${NUGET_PACKAGE_PLATFORM}/release/DirectXTex.lib)

target_include_directories(xrRender_R1_1 PUBLIC "${CMAKE_BINARY_DIR}/packages/directxmesh_desktop_2019.2024.6.5.1/include/")

## RenderDoc
target_include_directories(xrRender_R1_1 PUBLIC "${RENDERDOC_API}")
