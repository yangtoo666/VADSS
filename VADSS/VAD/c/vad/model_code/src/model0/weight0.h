
/**
 * Copyright 2022-2023 Huawei Technologies Co., Ltd
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "nnacl_c/base/concat_base.h"
#include "nnacl_c/conv_parameter.h"
#include "nnacl_c/errorcode.h"
#include "nnacl_c/fp32/arithmetic_self_fp32.h"
#include "nnacl_c/fp32/conv_common_fp32.h"
#include "nnacl_c/fp32/conv_depthwise_fp32.h"
#include "nnacl_c/fp32/matmul_fp32.h"
#include "nnacl_c/fp32/pack_fp32.h"
#include "nnacl_c/fp32/strided_slice_fp32.h"
#include "nnacl_c/fp32/transpose_fp32.h"
#include "nnacl_c/kernel/reshape.h"
#include "nnacl_c/op_base.h"
#include "nnacl_c/transpose_parameter.h"
#include "wrapper/base/strided_slice_wrapper.h"
#include "wrapper/fp32/matmul_fp32_wrapper.h"
#include "wrapper/fp32/transpose_fp32_wrapper.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
extern unsigned char *m0_buffer;
extern uint8_t *m0_weight;
extern int *m0_shape;
extern int *m0_offset;
enum STATUS {
  RET_OK = 0,
  RET_ERROR = 1,
};

extern int m0_thread_num;
extern const float m0_weight15[];  // classifier.weight
extern float *m0_weight17;  // 
extern float *m0_weight18;  // encoder.0.bias_online_pack
extern const float m0_weight19[];  // 
extern const float m0_weight20[];  // 
extern float *m0_weight21;  // classifier.bias_online_pack
extern const float m0_weight4[];  // encoder.0.weight
/// \brief Init model weight from buffer.

/// \param[in] weight_buffer The address of the weight binary file.
/// \param[in] weight_size The size of the weight file in bytes.
int Init0(void *weight_buffer, int weight_size);

