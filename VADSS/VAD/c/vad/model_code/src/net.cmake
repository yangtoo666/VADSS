include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include/)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../)
set(OP_SRC
    activation_fp32.c.o
    arithmetic_self_fp32.c.o
    common_func.c.o
    concat_base.c.o
    conv_common_fp32.c.o
    conv_depthwise_fp32.c.o
    matmul_fp32.c.o
    matmul_fp32_wrapper.c.o
    pack_fp32.c.o
    reshape.c.o
    strided_slice_fp32.c.o
    strided_slice_wrapper.c.o
    transpose_fp32.c.o
    transpose_fp32_wrapper.c.o
)
file(GLOB_RECURSE NET_SRC
     ${CMAKE_CURRENT_SOURCE_DIR}/*.cc
     ${CMAKE_CURRENT_SOURCE_DIR}/*.c
     )
add_library(net STATIC ${NET_SRC})
