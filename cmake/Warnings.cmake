add_library(domkrat3d_warnings INTERFACE)
add_library(domkrat3d::warnings ALIAS domkrat3d_warnings)

if(MSVC)
    target_compile_options(
        domkrat3d_warnings
        INTERFACE /W4 /permissive- /utf-8 /Zc:__cplusplus /EHsc
                  /w14165 /w44242 /w44254 /w44263 /w34265 /w34287 /w44296
                  /w44365 /w44388 /w44464 /w14545 /w14546 /w14547 /w14549
                  /w14555 /w34619 /w34640 /w24826 /w14905 /w14906 /w14928
    )
    if(DOMKRAT3D_WARNINGS_AS_ERRORS)
        target_compile_options(domkrat3d_warnings INTERFACE /WX)
    endif()
else()
    target_compile_options(
        domkrat3d_warnings
        INTERFACE
            -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Woverloaded-virtual
            -Wcast-align -Wunused -Wnull-dereference -Wdouble-promotion -Wformat=2
            -Wimplicit-fallthrough -Werror=return-type -Wno-unused-parameter
    )
    if(DOMKRAT3D_WARNINGS_AS_ERRORS)
        target_compile_options(domkrat3d_warnings INTERFACE -Werror)
    endif()
    if(DOMKRAT3D_ENABLE_COVERAGE)
        target_compile_options(domkrat3d_warnings INTERFACE --coverage -O0 -g)
        target_link_options(domkrat3d_warnings INTERFACE --coverage)
    endif()
    if(DOMKRAT3D_SANITIZE)
        target_compile_options(domkrat3d_warnings INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(domkrat3d_warnings INTERFACE -fsanitize=address,undefined)
    endif()
endif()
