#!/bin/bash
# Copyright (c) 2025 HiSilicon (Shanghai) Technologies Co., Ltd
# 完全对齐HiSpark AI SDK官方Sample的编译脚本

set -e

CUR_DIR=$(cd $(dirname $0) && pwd -P)

# ==================== 环境备份（编译后完美恢复SDK）====================
function prepare_env() {
    # 备份SDK原始文件，编译后恢复
    sample_cmakelists_content=$(< "$SDK_PATH/application/samples/CMakeLists.txt")
    cfg_content=$(< "$SDK_PATH/build/config/target_config/ws63/config.py")
    middleware_cmake_content=$(< "$SDK_PATH/middleware/utils/CMakeLists.txt")
}

function restore_sdk() {
    cd $CUR_DIR
    # 恢复所有修改的SDK文件，完全不留痕迹
    echo "$sample_cmakelists_content" > "$SDK_PATH/application/samples/CMakeLists.txt"
    echo "$cfg_content" > "$SDK_PATH/build/config/target_config/ws63/config.py"
    echo "$middleware_cmake_content" > "$SDK_PATH/middleware/utils/CMakeLists.txt"
    echo "SDK restored successfully"
}

# ==================== 环境校验（和官方Sample完全一致）====================
function set_build_env() {
    echo "========== Checking Environment =========="
    
    # 1. 校验SDK_PATH
    if [ -z "$SDK_PATH" ]; then
        echo "ERROR: 请设置SDK_PATH环境变量！示例：export SDK_PATH=/path/to/ws63_sdk/src"
        exit 1
    else
        echo "SDK_PATH=$SDK_PATH"
    fi

    # 2. 校验ADAPTOR_PATH
    if [ -z "$ADAPTOR_PATH" ]; then
        echo "ERROR: 请设置ADAPTOR_PATH环境变量！示例：export ADAPTOR_PATH=/path/to/ai_adaptor"
        exit 1
    else
        echo "ADAPTOR_PATH=$ADAPTOR_PATH"
    fi

    # 3. 校验模型静态库（必须提前用converter_lite生成）
    MODEL_LIB_DIR=${CUR_DIR}/model_code/build
    if [ ! -f "${MODEL_LIB_DIR}/libmicro_runtime.a" ]; then
        echo "ERROR: 请先执行模型转换，生成libmicro_runtime.a！"
        exit 1
    fi
    if [ ! -f "${MODEL_LIB_DIR}/src/libnet.a" ]; then
        echo "ERROR: 请先执行模型转换，生成libnet.a！"
        exit 1
    fi

    # 4. 拷贝模型库到SDK指定目录（官方规范）
    echo "Copy model libs to SDK..."
    mkdir -p $SDK_PATH/middleware/utils/ai_mcu/lib
    cp -f ${MODEL_LIB_DIR}/libmicro_runtime.a $SDK_PATH/middleware/utils/ai_mcu/lib/
    cp -f ${MODEL_LIB_DIR}/src/libnet.a $SDK_PATH/middleware/utils/ai_mcu/lib/

    # 5. 安装AI适配层到SDK（官方规范）
    export LANG="C"
    if [ ! -d "$SDK_PATH/middleware/utils/ai_mcu/adaptor" ]; then
        mkdir -p $SDK_PATH/middleware/utils/ai_mcu
        cp -rf $ADAPTOR_PATH/adaptor $SDK_PATH/middleware/utils/ai_mcu
        echo "Installed ai_mcu adaptor"
    fi

    if [ ! -f "$SDK_PATH/include/middleware/utils/ai.h" ]; then
        mkdir -p $SDK_PATH/include/middleware/utils
        cp -rf $ADAPTOR_PATH/include/ai.h $SDK_PATH/include/middleware/utils
        echo "Installed ai.h"
    fi
    echo "========== Environment OK =========="
}

# ==================== 注入SDK编译体系（和官方Sample完全一致）====================
function inject_sdk_config() {
    echo "========== Inject VAD config to SDK =========="
    export ENABLE_AI_CUSTOM_SAMPLE=y

    # 1. 注入编译开关到SDK的samples/CMakeLists.txt
    if ! grep -q "CONFIG_ENABLE_AI_CUSTOM_SAMPLE" "$SDK_PATH/application/samples/CMakeLists.txt"; then
        sed -i '/set(COMPONENT_NAME/a\\nset(CONFIG_ENABLE_AI_CUSTOM_SAMPLE "$ENV{ENABLE_AI_CUSTOM_SAMPLE}")' $SDK_PATH/application/samples/CMakeLists.txt
    fi

    # 2. 注入VAD工程到SDK编译树
    if ! grep -q "vad_build" "$SDK_PATH/application/samples/CMakeLists.txt"; then
        sed -i "/add_subdirectory_if_exist(custom)/i\if(DEFINED CONFIG_ENABLE_AI_CUSTOM_SAMPLE)\n add_subdirectory(${CUR_DIR} \${CMAKE_CURRENT_BINARY_DIR}/vad_build)\nendif()\n" $SDK_PATH/application/samples/CMakeLists.txt
    fi

    # 3. 添加ai_adaptor_cpu、sio、dma到SDK配置
    # ★★★ 核心修复：把 sio 和 dma 加入组件列表，让系统启动时初始化它们的时钟树！ ★★★
    if ! grep -q "ai_adaptor_cpu" "$SDK_PATH/build/config/target_config/ws63/config.py"; then
        python3 << EOF
import sys
sys.path.insert(0, "$SDK_PATH/build/config/target_config/ws63")
import config

must_have_comps = ['ai_adaptor_cpu', 'sio', 'dma']
for comp in must_have_comps:
    if comp not in config.target['ws63-liteos-app']['ram_component']:
        config.target['ws63-liteos-app']['ram_component'].append(comp)

with open("$SDK_PATH/build/config/target_config/ws63/config.py", "w") as f:
    f.write("target = ")
    f.write(repr(config.target))
    f.write("\ntarget_copy = {}\ntarget_group = {}\n")
EOF
        echo "Added ai_adaptor_cpu, sio, dma to config"
    fi

    # 4. 添加ai_mcu适配层到SDK编译
    if ! grep -q "ai_mcu/adaptor/cpu" "$SDK_PATH/middleware/utils/CMakeLists.txt"; then
        echo "add_subdirectory_if_exist(ai_mcu/adaptor/cpu)" >> "$SDK_PATH/middleware/utils/CMakeLists.txt"
        echo "Added ai_mcu adaptor to middleware"
    fi
}

# ==================== 编译固件 ====================
function build_firmware() {
    echo "========== Building VAD Firmware =========="
    cd $SDK_PATH

    # 编译flashboot（可选，和官方保持一致）
    if [ -f "$SDK_PATH/application/wb02_3.mk" ]; then
        echo "Building flashboot..."
        ./build.py -c ws63-flashboot
    fi

    # 编译主应用固件
    echo "Building ws63-liteos-app..."
    ./build.py -c ws63-liteos-app

    # 拷贝输出固件
    echo "========== Copy Output =========="
    mkdir -p $CUR_DIR/output
    FWPKG_SOURCE="$SDK_PATH/output/ws63/fwpkg/ws63-liteos-app/ws63-liteos-app_all.fwpkg"
    FWPKG_TARGET="$CUR_DIR/output/ws63-vad-liteos.fwpkg"

    if [ -f "$FWPKG_SOURCE" ]; then
        cp "$FWPKG_SOURCE" "$FWPKG_TARGET"
        echo "✅ Build Success! Output: $FWPKG_TARGET"
        ls -lh "$FWPKG_TARGET"
    else
        echo "❌ ERROR: Firmware not found!"
        find $SDK_PATH/output -name "*.fwpkg" -type f 2>/dev/null | head -5
        exit 1
    fi
}

# ==================== 主流程 ====================
# 清理功能
if [ "$1" = "clean" ]; then
    rm -rf "$CUR_DIR/output"
    rm -rf "$CUR_DIR/model_code/build"
    echo "Cleaned up build artifacts"
    exit 0
fi

# 异常捕获：编译失败自动恢复SDK
trap 'echo "ERROR: Build failed, restoring SDK..."; restore_sdk; exit 1' ERR

# 执行主流程
set_build_env
prepare_env
inject_sdk_config
build_firmware
restore_sdk

echo "========== All Done! =========="
