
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

#include "src/model0/weight0.h"
#include "src/model0/net0.h"

const unsigned char *m0_input0 = 0;
const unsigned char *m0_input1 = 0;
int SetInputs0(const void **inputs, int num) {
  if (inputs == NULL) {
    return RET_ERROR;
  }
  if (num !=2) {
    return RET_ERROR;
  }
	m0_input0 = (unsigned char *)inputs[0];
	m0_input1 = (unsigned char *)inputs[1];
  return RET_OK;
}
int GetBufferSize0() {
  return 12032;
}
int SetBuffer0( void *buffer) {
  m0_buffer = (unsigned char *)buffer;
  return RET_OK;
}
void FreeResource0() {
  m0_buffer= NULL;
  m0_input0 = NULL;
  m0_input1 = NULL;
  void **allocated[] = {
    (void**)&m0_weight18,
    (void**)&m0_weight17,
    (void**)&m0_weight21,

  };
  for (int i = 0; i < 3; ++i) {
    *(allocated[i]) = NULL;
  }
  if (m0_weight != NULL) {
    free(m0_weight);
    m0_weight = NULL;
  }
}
void Execute0(bool train_mode) {
  {
    memcpy((float *)(m0_buffer + 0), (float *)(m0_input0), 320);
  }
  {
    memcpy((float *)(m0_buffer + 320), (float *)(m0_buffer + 0), 320);
  }
  {
    PackNCHWToNHWCFp32((float *)(m0_buffer + 320), (float *)(m0_buffer + 0), 1, 80, 1, 0, 1);
  }
  {
    memset((float *)(m0_buffer + 4352), 0, 3840);
    memset((float *)(m0_buffer + 8192), 0, 3840);
    int thread_num = MSMIN(m0_thread_num, 1);
    ConvParameter conv_parameter = {{ "", 35, m0_thread_num, 0}, {0}, 1, 80, 1, 80, 1, 1, 0, 0, 0, 0, 1, 0, 1, 1, 80, 1, 1, 1, 1, 16, thread_num, 0, 0, (PadType)(0), (ActType)(0), 0, 0, 0};
    ConvFp32((float *)(m0_buffer + 0), (float *)(m0_buffer + 4352), m0_weight17, NULL, (float *)(m0_buffer + 8192), (float *)(m0_buffer + 320), 0, &conv_parameter);
  }
  {
    PackNHWCToNCHWFp32((float *)(m0_buffer + 320), (float *)(m0_buffer + 384), 1, 1, 16, 0, 1);
  }
  {
    memcpy((float *)(m0_buffer + 448), (float *)(m0_buffer + 384), 64);
  }
  {
    ElementAbs((float *)(m0_buffer + 448), (float *)(m0_buffer + 512), 16);
  }
  {
    memcpy((float *)(m0_buffer + 576), (float *)(m0_buffer + 512), 64);
  }
  {
    MicroMatmulParameter mat_mul_parameter = {(ActType)(1), 1, 1, 32, 0, 0, 0, 0, 1, 0, 0, 32, 16, 0, 0, 0, 1, 1, 1, false, true, false, true};
    for (int i = 0; i < 1; ++i) {
      const float *batch_a_ptr = (float *)(m0_buffer + 576) + i * 16;
      const float *batch_b_ptr = m0_weight4;
      float *batch_c_ptr = (float *)(m0_buffer + 0) + i * 32;
      MatmulLowMemory(batch_a_ptr, batch_b_ptr, batch_c_ptr, m0_weight18, (ActType)(1), 16, 1, 32, false, true);
    }
  }
  {
    memcpy((float *)(m0_buffer + 128), (float *)(m0_buffer + 0), 128);
  }
  {
uint8_t *cur_in_ptr = (uint8_t *)((float *)(m0_input1)) + 128;
uint8_t *cur_out_ptr = (uint8_t *)((float *)(m0_buffer + 640)) + 0;
    FastStride(cur_in_ptr, cur_out_ptr, 9, 1, 1, 128, 0);
  }
  {
		void *inputs_addr[] = {(float *)(m0_buffer + 640), (float *)(m0_buffer + 128), };
		int shape_0[] = {1, 9, 32, };
		int shape_1[] = {1, 1, 32, };
		int shape_2[] = {1, 10, 32, };
		int *inputs_output_shape[] = {shape_0, shape_1, shape_2, };
    Concat(inputs_addr, 2, 1, inputs_output_shape, 3, (float *)(m0_buffer + 1792), 0, 1, 4);
  }
  {
    TransposeParameter trans_param = {{ "", 162, m0_thread_num, 0}, {0, 2, 1}, 3, false, {320, 32, 1}, {320, 10, 1}, 3, 320};
    const int32_t output_shape[3] = {1, 32, 10};
    DoTransposeFp32((float *)(m0_buffer + 1792), (float *)(m0_buffer + 0), output_shape, trans_param.perm_, trans_param.strides_, trans_param.out_strides_, trans_param.data_num_, trans_param.num_axes_);
  }
  {
    memcpy((float *)(m0_buffer + 3072), (float *)(m0_buffer + 0), 1280);
  }
  {
    PackNCHWToNHWCFp32((float *)(m0_buffer + 3072), (float *)(m0_buffer + 0), 1, 10, 32, 0, 1);
  }
  {
    int thread_num = MSMIN(m0_thread_num, 1);
    ConvParameter conv_parameter = {{ "", 35, m0_thread_num, 0}, {0}, 1, 10, 1, 1, 1, 1, 0, 0, 0, 0, 32, 0, 1, 1, 10, 32, 1, 1, 1, 32, thread_num, 0, 0, (PadType)(0), (ActType)(0), 0, 0, 0};
    ConvDw((float *)(m0_buffer + 1280), (float *)(m0_buffer + 0), (float *)m0_weight19, (float *)m0_weight20, &conv_parameter, 0);
  }
  {
    PackNHWCToNCHWFp32((float *)(m0_buffer + 1280), (float *)(m0_buffer + 1408), 1, 1, 32, 0, 1);
  }
  {
    memcpy((float *)(m0_buffer + 1536), (float *)(m0_buffer + 1408), 128);
  }
  {
    memcpy((float *)(m0_buffer + 1664), (float *)(m0_buffer + 1536), 128);
  }
  {
    MicroMatmulParameter mat_mul_parameter = {(ActType)(0), 1, 1, 2, 0, 0, 0, 0, 1, 0, 0, 2, 32, 0, -671364704, 22844, 1, 1, 1, false, true, false, true};
    for (int i = 0; i < 1; ++i) {
      const float *batch_a_ptr = (float *)(m0_buffer + 1664) + i * 32;
      const float *batch_b_ptr = m0_weight15;
      float *batch_c_ptr = (float *)(m0_buffer + 3072) + i * 2;
      MatmulLowMemory(batch_a_ptr, batch_b_ptr, batch_c_ptr, m0_weight21, (ActType)(0), 32, 1, 2, false, true);
    }
  }
}
