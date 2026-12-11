find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(DOMKRAT3D_SHADERS
    scene.vert
    scene.frag
    sky.vert
    sky.frag
    ui.vert
    ui.frag
    post.vert
    post.frag
)

find_program(DOMKRAT3D_GLSLC glslc)
find_program(DOMKRAT3D_GLSLANG glslangValidator)

function(domkrat3d_compile_shaders target)
    set(shader_dir "${PROJECT_SOURCE_DIR}/shaders")
    set(spv_dir "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    set(generated_dir "${PROJECT_BINARY_DIR}/generated")
    file(MAKE_DIRECTORY "${spv_dir}" "${generated_dir}")

    set(spv_files "")
    set(use_prebuilt ${DOMKRAT3D_USE_PREBUILT_SHADERS})

    if(NOT use_prebuilt AND NOT DOMKRAT3D_GLSLC AND NOT DOMKRAT3D_GLSLANG)
        message(WARNING "No GLSL compiler found; using prebuilt SPIR-V from shaders/prebuilt")
        set(use_prebuilt TRUE)
    endif()

    foreach(shader IN LISTS DOMKRAT3D_SHADERS)
        set(source "${shader_dir}/${shader}")
        set(output "${spv_dir}/${shader}.spv")
        set(prebuilt "${shader_dir}/prebuilt/${shader}.spv")

        if(use_prebuilt)
            if(NOT EXISTS "${prebuilt}")
                message(FATAL_ERROR "Missing prebuilt shader ${prebuilt}. Install glslc or glslangValidator.")
            endif()
            add_custom_command(
                OUTPUT "${output}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${prebuilt}" "${output}"
                DEPENDS "${prebuilt}"
                COMMENT "Copying prebuilt ${shader}"
                VERBATIM
            )
        elseif(DOMKRAT3D_GLSLC)
            add_custom_command(
                OUTPUT "${output}"
                COMMAND "${DOMKRAT3D_GLSLC}" --target-env=vulkan1.1 -O -o "${output}" "${source}"
                DEPENDS "${source}"
                COMMENT "Compiling ${shader} with glslc"
                VERBATIM
            )
        else()
            add_custom_command(
                OUTPUT "${output}"
                COMMAND "${DOMKRAT3D_GLSLANG}" -V --target-env vulkan1.1 -o "${output}" "${source}"
                DEPENDS "${source}"
                COMMENT "Compiling ${shader} with glslangValidator"
                VERBATIM
            )
        endif()
        list(APPEND spv_files "${output}")
    endforeach()

    set(generated_header "${generated_dir}/shaders_generated.hpp")
    add_custom_command(
        OUTPUT "${generated_header}"
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/embed_spirv.py"
                --output "${generated_header}" --namespace "dk::shaders" ${spv_files}
        DEPENDS "${PROJECT_SOURCE_DIR}/tools/embed_spirv.py" ${spv_files}
        COMMENT "Embedding SPIR-V modules"
        VERBATIM
    )
    add_custom_target(domkrat3d_shaders DEPENDS "${generated_header}")
    target_sources(${target} PRIVATE "${generated_header}")
    add_dependencies(${target} domkrat3d_shaders)
    target_include_directories(${target} PRIVATE "${generated_dir}")
endfunction()
