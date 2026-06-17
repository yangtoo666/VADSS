#===============================================================================
# @brief    VAD + INMP441样例工程 CMake配置
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2025-2025. All rights reserved.
#===============================================================================

set(COMPONENT_NAME "vad_inmp441_sample")

# 源文件列表（添加I2S相关源文件，根据实际SDK路径调整）
set(SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai_main.c
   

       
    # 如果I2S驱动不在自动包含范围内，需要显式添加：
    # ${ROOT_DIR}/drivers/drivers/driver/i2s/i2s.c
    # ${ROOT_DIR}/drivers/drivers/driver/dma/dma.c
    
)

# 公共头文件路径（添加drivers路径）
set(PUBLIC_HEADER
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${ROOT_DIR}/include/middleware/utils
    ${ROOT_DIR}/middleware/utils
    # 关键：添加drivers头文件路径
    ${ROOT_DIR}/kernel/osal/include
    ${ROOT_DIR}/drivers/drivers/dma
    ${ROOT_DIR}/drivers/drivers/sio
    ${ROOT_DIR}/drivers/drivers
    ${ROOT_DIR}/include/drivers
    ${ROOT_DIR}/drivers/chips/ws63
)

# 链接库（确保链接I2S和DMA驱动库）
set(LIBS
    # 如果需要显式链接静态库：
    # i2s_driver
    # dma_driver
    PARENT_SCOPE
)

set(SOURCES "${SOURCES}" PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" PARENT_SCOPE)
set(LIBS "${LIBS}" PARENT_SCOPE)

build_component()