#!/bin/bash
ProjectDir="$(dirname "$(readlink -f "$0")")"

# ★ 使用 CubeIDE 传入的第一个参数 ($1) 作为工具路径，和 FSBL 保持一致！
STM32SigningTool="$1/STM32_SigningTool_CLI"

# 直接指定 Debug 目录下的 bin 文件
ProjectOut="$ProjectDir/Debug/992_AI_Image_Classification_Appli.bin"

# 生成签名后的文件名
ProjectConv="${ProjectOut%.*}-trusted.${ProjectOut##*.}"

# 删掉旧的签名文件
rm -f "$ProjectConv"

# 执行签名
"$STM32SigningTool" -bin "$ProjectOut" -nk -of 0x80000000 -t fsbl -hv 2.3 -o "$ProjectConv" -dump "$ProjectConv"

# 转换 hex
arm-none-eabi-objcopy -I binary "$ProjectConv" --change-addresses 0x70100400 -O ihex "$ProjectDir"/../../Binary/appli.hex
