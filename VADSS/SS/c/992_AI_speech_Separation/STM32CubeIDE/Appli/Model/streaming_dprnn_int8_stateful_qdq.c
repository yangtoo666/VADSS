/**
  ******************************************************************************
  * @file    streaming_dprnn_int8_stateful_qdq.c
  * @author  AST Embedded Analytics Research Platform
  * @date    2026-06-15T09:35:06+0800
  * @brief   AI Tool Automatic Code Generator for Embedded NN computing
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ******************************************************************************
  */

#include "ai_lite_inspect.h"
#include "ai_platform_interface.h"
#include "layers.h"
#include "core_convert.h"
#include "streaming_dprnn_int8_stateful_qdq.h"
#include "streaming_dprnn_int8_stateful_qdq_details.h"
#include "streaming_dprnn_int8_stateful_qdq_data.h"
#include "stai_events.h"

#include "ai_lite_inspect.h"

#include "lite_operators.h"
/*****************************************************************************/
#define STAI_INTERNAL_API_MAJOR               (1)
#define STAI_INTERNAL_API_MINOR               (0)
#define STAI_INTERNAL_API_MICRO               (0)

#define STAI_MAGIC                            (0xB1C00100)

/*****************************************************************************/
#define _STAI_CONCAT_ARG(a, b)     a ## b
#define STAI_CONCAT(a, b)         _STAI_CONCAT_ARG(a, b)

/*!  STAI_CAST SECTION                       *********************************/
#define STAI_CAST(type, expr) \
  ((type)(expr))


/*****************************************************************************/
#define STAI_SIZE(_size) \
  ((stai_size)(_size))

/*****************************************************************************/
#define STAI_INIT_BUFFER(_flags, _size, _address) \
  { \
    .size = (_size), \
    .address = (uintptr_t)(_address), \
    .flags = (_flags), \
  }

#define STAI_INIT_TENSOR(_name, _flags, _fmt, _size_bytes, _shape, _scale, _zeropoint) \
  { \
    .size_bytes = (_size_bytes), \
    .flags = (_flags), \
    .format = (stai_format)(_fmt), \
    .shape = STAI_PACK(_shape), \
    .scale = STAI_PACK(_scale), \
    .zeropoint = STAI_PACK(_zeropoint), \
    .name = (_name) \
  }

#define STAI_INIT_ARRAY(_size, _ptr) \
  { .size = STAI_SIZE(_size), .data = STAI_PACK(_ptr) }


#define STAI_CAST_ARRAY(_type, _size, _ptr) \
  { .size = STAI_SIZE(_size), .data = (_type)STAI_PACK(_ptr) }


#define STAI_DECLARE_ARRAY(_type, _size, ...) \
  { .size = STAI_SIZE(_size), .data = (_type[_size]) { STAI_PACK(__VA_ARGS__) } }


#define STAI_EMPTY_ARRAY() \
  { .size = 0, .data = NULL }


#define STAI_INIT_VERSION(_major, _minor, _micro) \
  { .major = (_major), .minor = (_minor), .micro = (_micro), .reserved = 0x0 }

/*****************************************************************************/
/**  Getters and setters  **/

#define STAI_GET_ARRAY_SIZE(nd_array) \
  (nd_array.size)


#define STAI_GET_ARRAY_ELEM(nd_array, pos) \
  (nd_array.data[(pos)])

#define _STAI_SET_ERROR(net_ctx, cond, value, exit) { \
  if (!(net_ctx)) { return STAI_ERROR_NETWORK_INVALID_CONTEXT_HANDLE; } \
  if (((uintptr_t)net_ctx) & (_STAI_CONTEXT_ALIGNMENT-1)) { return STAI_ERROR_NETWORK_INVALID_CONTEXT_ALIGNMENT; } \
  if (((value) >= STAI_ERROR_GENERIC) && (cond)) { \
    if ((net_ctx)->_return_code == STAI_SUCCESS) { \
      (net_ctx)->_return_code = (value); \
    } \
    return (exit); \
  } \
}

/*****************************************************************************/
/* TODO REMOVE THESE TWO MACROS */
#define STAI_EVENT_NODE_START_CB
#define STAI_EVENT_NODE_STOP_CB

#ifdef STAI_EVENT_NODE_START_CB
#ifndef _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB
  #define _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(_node_id, _buffers_size, ...) \
  if (net_ctx->_callback) { \
    const stai_event_node_start_stop _start_event = { \
      .node_id=(_node_id), \
      .buffers={ \
        .size=(_buffers_size), \
        .data=(stai_ptr const*)(const stai_ptr[_buffers_size])STAI_PACK(__VA_ARGS__) \
      } \
    }; \
    net_ctx->_callback(net_ctx->_callback_cookie, STAI_EVENT_NODE_START, (const void*)&_start_event); \
  }
#endif
#else
  #define _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(_node_id, _buffers_size, ...) \
    do { /* _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB() */ } while(0);
#endif      /* STAI_EVENT_NODE_START_CB */

#ifdef STAI_EVENT_NODE_STOP_CB
#ifndef _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB
  #define _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(_node_id, _buffers_size, ...) \
  if (net_ctx->_callback) { \
    const stai_event_node_start_stop _stop_event = { \
      .node_id=(_node_id), \
      .buffers={ \
        .size=(_buffers_size), \
        .data=(stai_ptr const*)(stai_ptr[_buffers_size])STAI_PACK(__VA_ARGS__) \
      } \
    }; \
    net_ctx->_callback(net_ctx->_callback_cookie, STAI_EVENT_NODE_STOP, (const void*)&_stop_event); \
  }
#endif
#else
  #define _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(_node_id, _buffers_size, ...) \
    do { /* _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB() */ } while(0);
#endif      /* STAI_EVENT_NODE_STOP_CB */


/*****************************************************************************/
#define _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_MODEL_SIGNATURE     "0x94cb1e94d1beb5aed049fd14622beea8"
#define _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_DATETIME            "2026-06-15T09:35:06+0800"
#define _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_COMPILE_DATETIME    __DATE__ " " __TIME__

#define _STAI_CONTEXT_ALIGNMENT        STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_ALIGNMENT

/*****************************************************************************/
#define g_streaming_dprnn_int8_stateful_qdq_activations_1     (NULL)




#if defined(HAVE_STREAMING_DPRNN_INT8_STATEFUL_QDQ_INFO)
/*****************************************************************************/
static const stai_network_info g_streaming_dprnn_int8_stateful_qdq_info = {
  .model_signature = _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_MODEL_SIGNATURE,
  .c_compile_datetime = _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_COMPILE_DATETIME,
  .c_model_name = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_MODEL_NAME,
  .c_model_datetime = _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_DATETIME,
  .c_model_signature = 0x0,
  .runtime_version = STAI_INIT_VERSION(12, 0, 0),
  .tool_version = STAI_INIT_VERSION(4, 0, 0),
  .api_version = STAI_INIT_VERSION(1, 0, 0),
  .n_macc = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_MACC_NUM,
  .n_nodes = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_NODES_NUM,
  .flags = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_FLAGS,
  .n_inputs = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM,
  .n_outputs = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_NUM,
  .n_activations = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM,
  .n_weights = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM,
  .n_states = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_STATES_NUM,
  .inputs = (stai_tensor[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM]) {
    STAI_INIT_TENSOR(
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_1_NAME,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_1_FLAGS,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_1_FORMAT,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 3, 1, 1, 4000),
      STAI_DECLARE_ARRAY(float, 1, 0.0075738993473351f),
      STAI_DECLARE_ARRAY(int16_t, 1, 0)),
    },
    .outputs = (stai_tensor[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_NUM]) {
    STAI_INIT_TENSOR(
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_1_NAME,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_1_FLAGS,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_1_FORMAT,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 3, 1, 1, 4000),
      STAI_DECLARE_ARRAY(float, 1, 0.010350062511861324f),
      STAI_DECLARE_ARRAY(int16_t, 1, 0)),
    STAI_INIT_TENSOR(
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_2_NAME,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_2_FLAGS,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_2_FORMAT,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_2_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 3, 1, 1, 4000),
      STAI_DECLARE_ARRAY(float, 1, 0.009405793622136116f),
      STAI_DECLARE_ARRAY(int16_t, 1, 0)),
    },
  .activations = (stai_tensor[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM]) {
    STAI_INIT_TENSOR(
      (NULL),
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATION_1_FLAGS,
      STAI_FORMAT_U8,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATION_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 2113232),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    },
  .weights = (stai_tensor[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM]) {
    STAI_INIT_TENSOR(
      (NULL),
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHT_1_FLAGS,
      STAI_FORMAT_U8,
      STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHT_1_SIZE_BYTES,
      STAI_DECLARE_ARRAY(int32_t, 1, 1101828),
      STAI_EMPTY_ARRAY(),
      STAI_EMPTY_ARRAY()),
    },

  .states = NULL
};
#endif

#define _STAI_CONTEXT_ACQUIRE(_net_ctx, _net_handle) \
  _stai_streaming_dprnn_int8_stateful_qdq_context* _net_ctx = (_stai_streaming_dprnn_int8_stateful_qdq_context*)(_net_handle); \
  STAI_ASSERT(_net_ctx != NULL) \
  _STAI_SET_ERROR(_net_ctx, _net_ctx->_magic != STAI_MAGIC, \
                  STAI_ERROR_NETWORK_INVALID_CONTEXT_HANDLE, _net_ctx->_return_code)


/*****************************************************************************/
static
void _stai_streaming_dprnn_int8_stateful_qdq_check(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  stai_size idx;

// Check activations status
  for (idx=0; idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM; idx++) {
    if (net_ctx->_activations[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM) ? STAI_FLAG_ACTIVATIONS : STAI_FLAG_NONE;
// Check inputs status
  for (idx=0; idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM; idx++) {
    if (net_ctx->_inputs[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM) ? STAI_FLAG_INPUTS : STAI_FLAG_NONE;

  // Check outputs status
  for (idx=0; idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_NUM; idx++) {
    if (net_ctx->_outputs[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_NUM) ? STAI_FLAG_OUTPUTS : STAI_FLAG_NONE;

// Check weights status
  for (idx=0; idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM; idx++) {
    if (net_ctx->_weights[idx] == NULL) break;
  }
  net_ctx->_flags |= (idx == STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM) ? STAI_FLAG_WEIGHTS : STAI_FLAG_NONE;
STAI_PRINT("  [_stai_network_check] flags: 0x%08x\n", net_ctx->_flags)
}


/*****************************************************************************/
STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_init(
  stai_network* network)
{
  /* Memory where to store internal context is provided by applications as a raw byte buffer */
  _stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx = (_stai_streaming_dprnn_int8_stateful_qdq_context*)(network);
  net_ctx->_return_code = STAI_SUCCESS;
  STAI_PRINT("[Entering Network Init] network(%p) context_size(%d)\n", net_ctx, (int32_t)sizeof(_stai_streaming_dprnn_int8_stateful_qdq_context))

  _STAI_SET_ERROR(net_ctx, STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE != sizeof(_stai_streaming_dprnn_int8_stateful_qdq_context),
                 STAI_ERROR_NETWORK_INVALID_CONTEXT_SIZE, net_ctx->_return_code)

  {
    const _stai_streaming_dprnn_int8_stateful_qdq_context _streaming_dprnn_int8_stateful_qdq_context = {
      ._magic = STAI_MAGIC,
      ._signature = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_MODEL_SIGNATURE,
      ._flags = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_FLAGS,
      ._return_code = STAI_SUCCESS,
      ._callback = NULL,
      ._callback_cookie = NULL,
      ._activations = {
      (stai_ptr)g_streaming_dprnn_int8_stateful_qdq_activations_1
      },
      ._weights = {
      (stai_ptr)g_streaming_dprnn_int8_stateful_qdq_weights_array
      },
      ._inputs = {
    NULL},
      ._outputs = {
    NULL,NULL},
    };

    // Deep copy of internal context to opaque buffer provided by app
    *net_ctx = _streaming_dprnn_int8_stateful_qdq_context;

    _stai_streaming_dprnn_int8_stateful_qdq_check(net_ctx);
  }

  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_deinit(
  stai_network* network)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  /*  Reset flags to initial state  */
  net_ctx->_flags = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_FLAGS;
  return net_ctx->_return_code;
}

/*****************************************************************************/



/* Int quant #0 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.10306362807750702f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #1 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_0_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.047231242060661316f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #2 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_BottleN_S_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.023487649857997894f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #3 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.025012202560901642f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #4 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_0_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.024843953549861908f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #5 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.10442519187927246f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #6 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_1_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724220931529999f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #7 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.016214050352573395f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #8 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_1_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.026907363906502724f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #9 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.08027271926403046f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #10 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_2_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04718940332531929f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #11 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.020277325063943863f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #12 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_2_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.031286198645830154f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #13 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.09588755667209625f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #14 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_3_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04719915613532066f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #15 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.022363755851984024f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #16 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_3_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.039172105491161346f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #17 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.15837179124355316f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #18 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_4_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0472157783806324f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #19 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.02313615195453167f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #20 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_4_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0451962985098362f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #21 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.15100158751010895f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #22 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_5_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #23 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.021205442026257515f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #24 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_5_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0472763292491436f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #25 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.12080437690019608f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #26 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_6_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0472121387720108f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #27 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.019286714494228363f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #28 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_0_separation_0_6_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04805484041571617f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #29 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.11825910955667496f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #30 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_0_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #31 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.029892783612012863f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #32 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_0_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.05581321939826012f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #33 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.14793993532657623f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #34 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_1_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #35 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.034068673849105835f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #36 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_1_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.06590548157691956f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #37 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.15242455899715424f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #38 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_2_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #39 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.03956969082355499f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #40 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_2_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.07482346147298813f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #41 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.1598939299583435f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #42 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_3_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #43 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04226010665297508f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #44 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_3_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.08774295449256897f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #45 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.18767017126083374f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #46 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_4_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #47 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0417868010699749f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #48 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_4_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.09200507402420044f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #49 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.19895979762077332f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #50 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_5_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #51 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.053416624665260315f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #52 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_5_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.1002764105796814f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #53 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.22480402886867523f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #54 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_6_act_Clip_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.04724409431219101f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #55 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.06699405610561371f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #56 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_separation_separation_1_separation_1_6_Add_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.10796952992677689f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #57 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_gen_masks_Conv_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.23050397634506226f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #58 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_Slice_1_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.23050397634506226f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #59 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.004266226664185524f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #60 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_decoder_1_ConvTranspose_output_0_upsample_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.004266226664185524f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #61 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_decoder_1_ConvTranspose_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.009405793622136116f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #62 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_decoder_1_ConvTranspose_output_0_weights_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.012644370086491108f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #63 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_Slice_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.23050397634506226f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #64 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0056927744299173355f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #65 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_decoder_ConvTranspose_output_0_upsample_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.0056927744299173355f),
    AI_PACK_INTQ_ZP(0)))

/* Int quant #66 */
AI_INTQ_INFO_LIST_OBJ_DECLARE(_decoder_ConvTranspose_output_0_output_array_intq, AI_STATIC,
  AI_BUFFER_META_FLAG_SCALE_FLOAT|AI_BUFFER_META_FLAG_ZEROPOINT_S8, 1,
  AI_PACK_INTQ_INFO(
    AI_PACK_INTQ_SCALE(0.010350062511861324f),
    AI_PACK_INTQ_ZP(0)))



/* Array#0 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#1 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#2 */
AI_ARRAY_OBJ_DECLARE(
  _BottleN_S_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#3 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#4 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#5 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#6 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#7 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#8 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#9 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#10 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#11 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#12 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#13 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#14 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#15 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#16 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#17 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#18 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#19 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#20 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#21 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#22 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#23 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#24 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#25 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#26 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#27 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#28 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#29 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#30 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#31 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#32 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#33 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#34 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#35 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#36 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#37 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#38 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#39 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#40 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#41 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#42 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#43 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#44 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#45 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#46 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#47 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#48 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#49 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#50 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#51 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#52 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#53 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#54 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_act_Clip_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#55 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#56 */
AI_ARRAY_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_Add_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 63872, AI_STATIC)

/* Array#57 */
AI_ARRAY_OBJ_DECLARE(
  _gen_masks_Conv_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 255488, AI_STATIC)

/* Array#58 */
AI_ARRAY_OBJ_DECLARE(
  _Slice_1_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#59 */
AI_ARRAY_OBJ_DECLARE(
  _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output_array, AI_ARRAY_FORMAT_FLOAT,
  NULL, NULL, 127744, AI_STATIC)

/* Array#60 */
AI_ARRAY_OBJ_DECLARE(
  _activation_1_Sigmoid_output_0_output_array, AI_ARRAY_FORMAT_FLOAT,
  NULL, NULL, 127744, AI_STATIC)

/* Array#61 */
AI_ARRAY_OBJ_DECLARE(
  _Mul_1_output_0_output_array, AI_ARRAY_FORMAT_FLOAT,
  NULL, NULL, 127744, AI_STATIC)

/* Array#62 */
AI_ARRAY_OBJ_DECLARE(
  _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#63 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_upsample_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 1020160, AI_STATIC)

/* Array#64 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_output_array, AI_ARRAY_FORMAT_S8|AI_FMT_FLAG_IS_IO,
  NULL, NULL, 4000, AI_STATIC)

/* Array#65 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_weights_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 4096, AI_STATIC)

/* Array#66 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_bias_array, AI_ARRAY_FORMAT_S32,
  NULL, NULL, 1, AI_STATIC)

/* Array#67 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_scratch0_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 21508, AI_STATIC)

/* Array#68 */
AI_ARRAY_OBJ_DECLARE(
  _Slice_output_0_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#69 */
AI_ARRAY_OBJ_DECLARE(
  _activation_Sigmoid_output_0_output_array, AI_ARRAY_FORMAT_FLOAT,
  NULL, NULL, 127744, AI_STATIC)

/* Array#70 */
AI_ARRAY_OBJ_DECLARE(
  _Mul_output_0_output_array, AI_ARRAY_FORMAT_FLOAT,
  NULL, NULL, 127744, AI_STATIC)

/* Array#71 */
AI_ARRAY_OBJ_DECLARE(
  _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 127744, AI_STATIC)

/* Array#72 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_upsample_output_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 1020160, AI_STATIC)

/* Array#73 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_output_array, AI_ARRAY_FORMAT_S8|AI_FMT_FLAG_IS_IO,
  NULL, NULL, 4000, AI_STATIC)

/* Array#74 */
AI_ARRAY_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_scratch0_array, AI_ARRAY_FORMAT_S8,
  NULL, NULL, 21508, AI_STATIC)



/* Tensor #0 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_act_Clip_output_0_output, AI_STATIC,
  36, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_0_act_Clip_output_0_output_array, &_separation_separation_0_separation_0_0_act_Clip_output_0_output_array_intq)

/* Tensor #1 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output, AI_STATIC,
  38, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output_array, &_separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #2 */
AI_TENSOR_OBJ_DECLARE(
  _BottleN_S_Conv_output_0_output, AI_STATIC,
  1, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_BottleN_S_Conv_output_0_output_array, &_BottleN_S_Conv_output_0_output_array_intq)

/* Tensor #3 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_Add_output_0_output, AI_STATIC,
  31, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_0_Add_output_0_output_array, &_separation_separation_0_separation_0_0_Add_output_0_output_array_intq)

/* Tensor #4 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output, AI_STATIC,
  33, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output_array, &_separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #5 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_act_Clip_output_0_output, AI_STATIC,
  51, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_1_act_Clip_output_0_output_array, &_separation_separation_0_separation_0_1_act_Clip_output_0_output_array_intq)

/* Tensor #6 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output, AI_STATIC,
  53, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output_array, &_separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #7 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_Add_output_0_output, AI_STATIC,
  45, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_1_Add_output_0_output_array, &_separation_separation_0_separation_0_1_Add_output_0_output_array_intq)

/* Tensor #8 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output, AI_STATIC,
  47, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output_array, &_separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #9 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_act_Clip_output_0_output, AI_STATIC,
  66, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_2_act_Clip_output_0_output_array, &_separation_separation_0_separation_0_2_act_Clip_output_0_output_array_intq)

/* Tensor #10 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output, AI_STATIC,
  68, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output_array, &_separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #11 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_Add_output_0_output, AI_STATIC,
  60, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_2_Add_output_0_output_array, &_separation_separation_0_separation_0_2_Add_output_0_output_array_intq)

/* Tensor #12 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output, AI_STATIC,
  62, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output_array, &_separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #13 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_act_Clip_output_0_output, AI_STATIC,
  81, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_3_act_Clip_output_0_output_array, &_separation_separation_0_separation_0_3_act_Clip_output_0_output_array_intq)

/* Tensor #14 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output, AI_STATIC,
  83, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output_array, &_separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #15 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_Add_output_0_output, AI_STATIC,
  75, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_3_Add_output_0_output_array, &_separation_separation_0_separation_0_3_Add_output_0_output_array_intq)

/* Tensor #16 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output, AI_STATIC,
  77, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output_array, &_separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #17 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_act_Clip_output_0_output, AI_STATIC,
  96, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_4_act_Clip_output_0_output_array, &_separation_separation_0_separation_0_4_act_Clip_output_0_output_array_intq)

/* Tensor #18 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output, AI_STATIC,
  98, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output_array, &_separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #19 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_Add_output_0_output, AI_STATIC,
  90, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_4_Add_output_0_output_array, &_separation_separation_0_separation_0_4_Add_output_0_output_array_intq)

/* Tensor #20 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output, AI_STATIC,
  92, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output_array, &_separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #21 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_act_Clip_output_0_output, AI_STATIC,
  111, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_5_act_Clip_output_0_output_array, &_separation_separation_0_separation_0_5_act_Clip_output_0_output_array_intq)

/* Tensor #22 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output, AI_STATIC,
  113, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output_array, &_separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #23 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_Add_output_0_output, AI_STATIC,
  105, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_5_Add_output_0_output_array, &_separation_separation_0_separation_0_5_Add_output_0_output_array_intq)

/* Tensor #24 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output, AI_STATIC,
  107, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output_array, &_separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #25 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_act_Clip_output_0_output, AI_STATIC,
  126, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_6_act_Clip_output_0_output_array, &_separation_separation_0_separation_0_6_act_Clip_output_0_output_array_intq)

/* Tensor #26 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output, AI_STATIC,
  128, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output_array, &_separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #27 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_Add_output_0_output, AI_STATIC,
  120, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_6_Add_output_0_output_array, &_separation_separation_0_separation_0_6_Add_output_0_output_array_intq)

/* Tensor #28 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output, AI_STATIC,
  122, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output_array, &_separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #29 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_act_Clip_output_0_output, AI_STATIC,
  140, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_0_act_Clip_output_0_output_array, &_separation_separation_1_separation_1_0_act_Clip_output_0_output_array_intq)

/* Tensor #30 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output, AI_STATIC,
  142, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output_array, &_separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #31 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_Add_output_0_output, AI_STATIC,
  135, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_0_Add_output_0_output_array, &_separation_separation_1_separation_1_0_Add_output_0_output_array_intq)

/* Tensor #32 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output, AI_STATIC,
  137, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output_array, &_separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #33 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_act_Clip_output_0_output, AI_STATIC,
  155, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_1_act_Clip_output_0_output_array, &_separation_separation_1_separation_1_1_act_Clip_output_0_output_array_intq)

/* Tensor #34 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output, AI_STATIC,
  157, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output_array, &_separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #35 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_Add_output_0_output, AI_STATIC,
  149, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_1_Add_output_0_output_array, &_separation_separation_1_separation_1_1_Add_output_0_output_array_intq)

/* Tensor #36 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output, AI_STATIC,
  151, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output_array, &_separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #37 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_act_Clip_output_0_output, AI_STATIC,
  170, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_2_act_Clip_output_0_output_array, &_separation_separation_1_separation_1_2_act_Clip_output_0_output_array_intq)

/* Tensor #38 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output, AI_STATIC,
  172, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output_array, &_separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #39 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_Add_output_0_output, AI_STATIC,
  164, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_2_Add_output_0_output_array, &_separation_separation_1_separation_1_2_Add_output_0_output_array_intq)

/* Tensor #40 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output, AI_STATIC,
  166, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output_array, &_separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #41 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_act_Clip_output_0_output, AI_STATIC,
  185, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_3_act_Clip_output_0_output_array, &_separation_separation_1_separation_1_3_act_Clip_output_0_output_array_intq)

/* Tensor #42 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output, AI_STATIC,
  187, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output_array, &_separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #43 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_Add_output_0_output, AI_STATIC,
  179, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_3_Add_output_0_output_array, &_separation_separation_1_separation_1_3_Add_output_0_output_array_intq)

/* Tensor #44 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output, AI_STATIC,
  181, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output_array, &_separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #45 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_act_Clip_output_0_output, AI_STATIC,
  200, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_4_act_Clip_output_0_output_array, &_separation_separation_1_separation_1_4_act_Clip_output_0_output_array_intq)

/* Tensor #46 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output, AI_STATIC,
  202, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output_array, &_separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #47 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_Add_output_0_output, AI_STATIC,
  194, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_4_Add_output_0_output_array, &_separation_separation_1_separation_1_4_Add_output_0_output_array_intq)

/* Tensor #48 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output, AI_STATIC,
  196, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output_array, &_separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #49 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_act_Clip_output_0_output, AI_STATIC,
  215, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_5_act_Clip_output_0_output_array, &_separation_separation_1_separation_1_5_act_Clip_output_0_output_array_intq)

/* Tensor #50 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output, AI_STATIC,
  217, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output_array, &_separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #51 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_Add_output_0_output, AI_STATIC,
  209, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_5_Add_output_0_output_array, &_separation_separation_1_separation_1_5_Add_output_0_output_array_intq)

/* Tensor #52 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output, AI_STATIC,
  211, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output_array, &_separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #53 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_act_Clip_output_0_output, AI_STATIC,
  230, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_6_act_Clip_output_0_output_array, &_separation_separation_1_separation_1_6_act_Clip_output_0_output_array_intq)

/* Tensor #54 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output, AI_STATIC,
  232, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output_array, &_separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output_array_intq)

/* Tensor #55 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_Add_output_0_output, AI_STATIC,
  224, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_6_Add_output_0_output_array, &_separation_separation_1_separation_1_6_Add_output_0_output_array_intq)

/* Tensor #56 */
AI_TENSOR_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output, AI_STATIC,
  226, 0x1,
  AI_SHAPE_INIT(4, 1, 128, 1, 499), AI_STRIDE_INIT(4, 1, 1, 128, 128),
  1, &_separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output_array, &_separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output_array_intq)

/* Tensor #57 */
AI_TENSOR_OBJ_DECLARE(
  _Slice_1_output_0_output, AI_STATIC,
  9, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_Slice_1_output_0_output_array, &_Slice_1_output_0_output_array_intq)

/* Tensor #58 */
AI_TENSOR_OBJ_DECLARE(
  _gen_masks_Conv_output_0_output, AI_STATIC,
  28, 0x1,
  AI_SHAPE_INIT(4, 1, 512, 1, 499), AI_STRIDE_INIT(4, 1, 1, 512, 512),
  1, &_gen_masks_Conv_output_0_output_array, &_gen_masks_Conv_output_0_output_array_intq)

/* Tensor #59 */
AI_TENSOR_OBJ_DECLARE(
  _Mul_1_output_0_output, AI_STATIC,
  5, 0x0,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 4, 4, 1024, 1024),
  1, &_Mul_1_output_0_output_array, NULL)

/* Tensor #60 */
AI_TENSOR_OBJ_DECLARE(
  _activation_1_Sigmoid_output_0_output, AI_STATIC,
  12, 0x0,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 4, 4, 1024, 1024),
  1, &_activation_1_Sigmoid_output_0_output_array, NULL)

/* Tensor #61 */
AI_TENSOR_OBJ_DECLARE(
  _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output, AI_STATIC,
  22, 0x0,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 4, 4, 1024, 1024),
  1, &_encoder_Conv_output_0_0_0__Mul_output_0_conversion_output_array, NULL)

/* Tensor #62 */
AI_TENSOR_OBJ_DECLARE(
  _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output, AI_STATIC,
  4, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output_array, &_Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output_array_intq)

/* Tensor #63 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_upsample_output, AI_STATIC,
  17, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 3985), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_decoder_1_ConvTranspose_output_0_upsample_output_array, &_decoder_1_ConvTranspose_output_0_upsample_output_array_intq)

/* Tensor #64 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_bias, AI_STATIC,
  14, 0x0,
  AI_SHAPE_INIT(4, 1, 1, 1, 1), AI_STRIDE_INIT(4, 4, 4, 4, 4),
  1, &_decoder_1_ConvTranspose_output_0_bias_array, NULL)

/* Tensor #65 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_output, AI_STATIC,
  15, 0x1,
  AI_SHAPE_INIT(4, 1, 1, 1, 4000), AI_STRIDE_INIT(4, 1, 1, 1, 1),
  1, &_decoder_1_ConvTranspose_output_0_output_array, &_decoder_1_ConvTranspose_output_0_output_array_intq)

/* Tensor #66 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_scratch0, AI_STATIC,
  16, 0x0,
  AI_SHAPE_INIT(4, 1, 21508, 1, 1), AI_STRIDE_INIT(4, 1, 1, 21508, 21508),
  1, &_decoder_1_ConvTranspose_output_0_scratch0_array, NULL)

/* Tensor #67 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_weights, AI_STATIC,
  18, 0x1,
  AI_SHAPE_INIT(4, 256, 1, 16, 1), AI_STRIDE_INIT(4, 1, 256, 256, 256),
  1, &_decoder_1_ConvTranspose_output_0_weights_array, &_decoder_1_ConvTranspose_output_0_weights_array_intq)

/* Tensor #68 */
AI_TENSOR_OBJ_DECLARE(
  _Slice_output_0_output, AI_STATIC,
  11, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_Slice_output_0_output_array, &_Slice_output_0_output_array_intq)

/* Tensor #69 */
AI_TENSOR_OBJ_DECLARE(
  _Mul_output_0_output, AI_STATIC,
  7, 0x0,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 4, 4, 1024, 1024),
  1, &_Mul_output_0_output_array, NULL)

/* Tensor #70 */
AI_TENSOR_OBJ_DECLARE(
  _activation_Sigmoid_output_0_output, AI_STATIC,
  13, 0x0,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 4, 4, 1024, 1024),
  1, &_activation_Sigmoid_output_0_output_array, NULL)

/* Tensor #71 */
AI_TENSOR_OBJ_DECLARE(
  _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output, AI_STATIC,
  6, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 499), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output_array, &_Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output_array_intq)

/* Tensor #72 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_upsample_output, AI_STATIC,
  21, 0x1,
  AI_SHAPE_INIT(4, 1, 256, 1, 3985), AI_STRIDE_INIT(4, 1, 1, 256, 256),
  1, &_decoder_ConvTranspose_output_0_upsample_output_array, &_decoder_ConvTranspose_output_0_upsample_output_array_intq)

/* Tensor #73 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_output, AI_STATIC,
  19, 0x1,
  AI_SHAPE_INIT(4, 1, 1, 1, 4000), AI_STRIDE_INIT(4, 1, 1, 1, 1),
  1, &_decoder_ConvTranspose_output_0_output_array, &_decoder_ConvTranspose_output_0_output_array_intq)

/* Tensor #74 */
AI_TENSOR_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_scratch0, AI_STATIC,
  20, 0x0,
  AI_SHAPE_INIT(4, 1, 21508, 1, 1), AI_STRIDE_INIT(4, 1, 1, 21508, 21508),
  1, &_decoder_ConvTranspose_output_0_scratch0_array, NULL)



AI_STATIC_CONST ai_i8 _separation_separation_0_separation_0_0_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 4, 7, 9, 11, 13, 15, 17, 20, 22, 24, 26, 28, 31, 33, 35, 37, 39, 41, 44, 46, 48, 50, 52, 55, 57, 59, 61, 63, 65, 68, 70, 72, 74, 76, 79, 81, 83, 85, 87, 89, 92, 94, 96, 98, 100, 103, 105, 107, 109, 111, 113, 116, 118, 120, 122, 124, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_0_separation_0_0_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_0_separation_0_0_act_Clip_output_0_nl_params_data, _separation_separation_0_separation_0_0_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_0_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_act_Clip_output_0_layer, 104,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_0_separation_0_0_act_Clip_output_0_chain,
  NULL, &_separation_separation_0_separation_0_0_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_0_separation_0_0_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_BottleN_S_Conv_output_0_output, &_separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_0_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_0_Add_output_0_layer, 113,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_0_separation_0_0_Add_output_0_chain,
  NULL, &_separation_separation_0_separation_0_0_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_0_separation_0_1_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 4, 7, 9, 11, 13, 15, 18, 20, 22, 24, 27, 29, 31, 33, 35, 38, 40, 42, 44, 46, 49, 51, 53, 55, 57, 60, 62, 64, 66, 69, 71, 73, 75, 77, 80, 82, 84, 86, 88, 91, 93, 95, 97, 99, 102, 104, 106, 108, 111, 113, 115, 117, 119, 122, 124, 126, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_0_separation_0_1_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_0_separation_0_1_act_Clip_output_0_nl_params_data, _separation_separation_0_separation_0_1_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_1_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_act_Clip_output_0_layer, 119,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_0_separation_0_1_act_Clip_output_0_chain,
  NULL, &_separation_separation_0_separation_0_1_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_0_separation_0_1_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_0_separation_0_0_Add_output_0_output, &_separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_1_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_1_Add_output_0_layer, 128,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_0_separation_0_1_Add_output_0_chain,
  NULL, &_separation_separation_0_separation_0_1_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_0_separation_0_2_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 5, 7, 9, 10, 12, 14, 15, 17, 19, 20, 22, 24, 26, 27, 29, 31, 32, 34, 36, 37, 39, 41, 43, 44, 46, 48, 49, 51, 53, 54, 56, 58, 60, 61, 63, 65, 66, 68, 70, 71, 73, 75, 77, 78, 80, 82, 83, 85, 87, 88, 90, 92, 94, 95, 97, 99, 100, 102, 104, 105, 107, 109, 111, 112, 114, 116, 117, 119, 121, 122, 124, 126, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_0_separation_0_2_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_0_separation_0_2_act_Clip_output_0_nl_params_data, _separation_separation_0_separation_0_2_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_2_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_act_Clip_output_0_layer, 134,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_0_separation_0_2_act_Clip_output_0_chain,
  NULL, &_separation_separation_0_separation_0_2_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_0_separation_0_2_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_0_separation_0_1_Add_output_0_output, &_separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_2_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_2_Add_output_0_layer, 143,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_0_separation_0_2_Add_output_0_chain,
  NULL, &_separation_separation_0_separation_0_2_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_0_separation_0_3_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 33, 35, 37, 39, 41, 43, 45, 47, 49, 51, 53, 55, 57, 59, 61, 63, 65, 67, 69, 71, 73, 75, 77, 79, 81, 83, 85, 87, 89, 91, 93, 95, 98, 100, 102, 104, 106, 108, 110, 112, 114, 116, 118, 120, 122, 124, 126, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_0_separation_0_3_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_0_separation_0_3_act_Clip_output_0_nl_params_data, _separation_separation_0_separation_0_3_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_3_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_act_Clip_output_0_layer, 149,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_0_separation_0_3_act_Clip_output_0_chain,
  NULL, &_separation_separation_0_separation_0_3_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_0_separation_0_3_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_0_separation_0_2_Add_output_0_output, &_separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_3_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_3_Add_output_0_layer, 158,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_0_separation_0_3_Add_output_0_chain,
  NULL, &_separation_separation_0_separation_0_3_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_0_separation_0_4_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 7, 10, 13, 17, 20, 23, 27, 30, 34, 37, 40, 44, 47, 50, 54, 57, 60, 64, 67, 70, 74, 77, 81, 84, 87, 91, 94, 97, 101, 104, 107, 111, 114, 117, 121, 124, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_0_separation_0_4_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_0_separation_0_4_act_Clip_output_0_nl_params_data, _separation_separation_0_separation_0_4_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_4_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_act_Clip_output_0_layer, 164,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_0_separation_0_4_act_Clip_output_0_chain,
  NULL, &_separation_separation_0_separation_0_4_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_0_separation_0_4_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_0_separation_0_3_Add_output_0_output, &_separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_4_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_4_Add_output_0_layer, 173,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_0_separation_0_4_Add_output_0_chain,
  NULL, &_separation_separation_0_separation_0_4_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_0_separation_0_5_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 6, 10, 13, 16, 19, 22, 26, 29, 32, 35, 38, 42, 45, 48, 51, 54, 58, 61, 64, 67, 70, 74, 77, 80, 83, 86, 89, 93, 96, 99, 102, 105, 109, 112, 115, 118, 121, 125, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_0_separation_0_5_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_0_separation_0_5_act_Clip_output_0_nl_params_data, _separation_separation_0_separation_0_5_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_5_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_act_Clip_output_0_layer, 179,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_0_separation_0_5_act_Clip_output_0_chain,
  NULL, &_separation_separation_0_separation_0_5_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_0_separation_0_5_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_0_separation_0_4_Add_output_0_output, &_separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_5_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_5_Add_output_0_layer, 188,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_0_separation_0_5_Add_output_0_chain,
  NULL, &_separation_separation_0_separation_0_5_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_0_separation_0_6_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 5, 8, 10, 13, 15, 18, 20, 23, 26, 28, 31, 33, 36, 38, 41, 43, 46, 49, 51, 54, 56, 59, 61, 64, 67, 69, 72, 74, 77, 79, 82, 84, 87, 90, 92, 95, 97, 100, 102, 105, 107, 110, 113, 115, 118, 120, 123, 125, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_0_separation_0_6_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_0_separation_0_6_act_Clip_output_0_nl_params_data, _separation_separation_0_separation_0_6_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_6_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_act_Clip_output_0_layer, 194,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_0_separation_0_6_act_Clip_output_0_chain,
  NULL, &_separation_separation_0_separation_0_6_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_0_separation_0_6_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_0_separation_0_5_Add_output_0_output, &_separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_0_separation_0_6_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_0_separation_0_6_Add_output_0_layer, 203,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_0_separation_0_6_Add_output_0_chain,
  NULL, &_separation_separation_0_separation_0_6_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_1_separation_1_0_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 5, 8, 10, 13, 15, 18, 20, 23, 25, 28, 30, 33, 35, 38, 40, 43, 45, 48, 50, 53, 55, 58, 60, 63, 65, 68, 70, 73, 75, 78, 80, 83, 85, 88, 90, 93, 95, 98, 100, 103, 105, 108, 110, 113, 115, 118, 120, 123, 125, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_1_separation_1_0_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_1_separation_1_0_act_Clip_output_0_nl_params_data, _separation_separation_1_separation_1_0_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_0_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_act_Clip_output_0_layer, 209,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_1_separation_1_0_act_Clip_output_0_chain,
  NULL, &_separation_separation_1_separation_1_0_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_1_separation_1_0_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_0_separation_0_6_Add_output_0_output, &_separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_0_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_0_Add_output_0_layer, 218,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_1_separation_1_0_Add_output_0_chain,
  NULL, &_separation_separation_1_separation_1_0_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_1_separation_1_1_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 6, 9, 13, 16, 19, 22, 25, 28, 31, 34, 38, 41, 44, 47, 50, 53, 56, 59, 63, 66, 69, 72, 75, 78, 81, 85, 88, 91, 94, 97, 100, 103, 106, 110, 113, 116, 119, 122, 125, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_1_separation_1_1_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_1_separation_1_1_act_Clip_output_0_nl_params_data, _separation_separation_1_separation_1_1_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_1_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_act_Clip_output_0_layer, 224,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_1_separation_1_1_act_Clip_output_0_chain,
  NULL, &_separation_separation_1_separation_1_1_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_1_separation_1_1_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_1_separation_1_0_Add_output_0_output, &_separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_1_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_1_Add_output_0_layer, 233,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_1_separation_1_1_Add_output_0_chain,
  NULL, &_separation_separation_1_separation_1_1_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_1_separation_1_2_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 6, 10, 13, 16, 19, 23, 26, 29, 32, 35, 39, 42, 45, 48, 52, 55, 58, 61, 65, 68, 71, 74, 77, 81, 84, 87, 90, 94, 97, 100, 103, 106, 110, 113, 116, 119, 123, 126, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_1_separation_1_2_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_1_separation_1_2_act_Clip_output_0_nl_params_data, _separation_separation_1_separation_1_2_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_2_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_act_Clip_output_0_layer, 239,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_1_separation_1_2_act_Clip_output_0_chain,
  NULL, &_separation_separation_1_separation_1_2_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_1_separation_1_2_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_1_separation_1_1_Add_output_0_output, &_separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_2_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_2_Add_output_0_layer, 248,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_1_separation_1_2_Add_output_0_chain,
  NULL, &_separation_separation_1_separation_1_2_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_1_separation_1_3_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 7, 10, 14, 17, 20, 24, 27, 30, 34, 37, 41, 44, 47, 51, 54, 58, 61, 64, 68, 71, 74, 78, 81, 85, 88, 91, 95, 98, 102, 105, 108, 112, 115, 118, 122, 125, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_1_separation_1_3_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_1_separation_1_3_act_Clip_output_0_nl_params_data, _separation_separation_1_separation_1_3_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_3_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_act_Clip_output_0_layer, 254,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_1_separation_1_3_act_Clip_output_0_chain,
  NULL, &_separation_separation_1_separation_1_3_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_1_separation_1_3_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_1_separation_1_2_Add_output_0_output, &_separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_3_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_3_Add_output_0_layer, 263,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_1_separation_1_3_Add_output_0_chain,
  NULL, &_separation_separation_1_separation_1_3_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_1_separation_1_4_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 60, 64, 68, 72, 75, 79, 83, 87, 91, 95, 99, 103, 107, 111, 115, 119, 123, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_1_separation_1_4_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_1_separation_1_4_act_Clip_output_0_nl_params_data, _separation_separation_1_separation_1_4_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_4_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_act_Clip_output_0_layer, 269,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_1_separation_1_4_act_Clip_output_0_chain,
  NULL, &_separation_separation_1_separation_1_4_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_1_separation_1_4_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_1_separation_1_3_Add_output_0_output, &_separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_4_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_4_Add_output_0_layer, 278,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_1_separation_1_4_Add_output_0_chain,
  NULL, &_separation_separation_1_separation_1_4_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_1_separation_1_5_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 8, 13, 17, 21, 25, 29, 34, 38, 42, 46, 51, 55, 59, 63, 67, 72, 76, 80, 84, 88, 93, 97, 101, 105, 109, 114, 118, 122, 126, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_1_separation_1_5_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_1_separation_1_5_act_Clip_output_0_nl_params_data, _separation_separation_1_separation_1_5_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_5_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_act_Clip_output_0_layer, 284,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_1_separation_1_5_act_Clip_output_0_chain,
  NULL, &_separation_separation_1_separation_1_5_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_1_separation_1_5_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_1_separation_1_4_Add_output_0_output, &_separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_5_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_5_Add_output_0_layer, 293,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_1_separation_1_5_Add_output_0_chain,
  NULL, &_separation_separation_1_separation_1_5_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_i8 _separation_separation_1_separation_1_6_act_Clip_output_0_nl_params_data[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 10, 14, 19, 24, 29, 33, 38, 43, 48, 52, 57, 62, 67, 71, 76, 81, 86, 90, 95, 100, 105, 109, 114, 119, 124, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127 };
AI_ARRAY_OBJ_DECLARE(
    _separation_separation_1_separation_1_6_act_Clip_output_0_nl_params, AI_ARRAY_FORMAT_S8,
    _separation_separation_1_separation_1_6_act_Clip_output_0_nl_params_data, _separation_separation_1_separation_1_6_act_Clip_output_0_nl_params_data, 256, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_act_Clip_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_6_act_Clip_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_act_Clip_output_0_layer, 299,
  NL_TYPE, 0x0, NULL,
  nl, forward_nl_integer,
  &_separation_separation_1_separation_1_6_act_Clip_output_0_chain,
  NULL, &_separation_separation_1_separation_1_6_act_Clip_output_0_layer, AI_STATIC, 
  .nl_params = &_separation_separation_1_separation_1_6_act_Clip_output_0_nl_params, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_Add_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_separation_separation_1_separation_1_5_Add_output_0_output, &_separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_separation_separation_1_separation_1_6_Add_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _separation_separation_1_separation_1_6_Add_output_0_layer, 308,
  ELTWISE_INTEGER_TYPE, 0x0, NULL,
  eltwise_integer, forward_eltwise_integer_INT8,
  &_separation_separation_1_separation_1_6_Add_output_0_chain,
  NULL, &_separation_separation_1_separation_1_6_Add_output_0_layer, AI_STATIC, 
  .operation = ai_sum_f32, 
  .buffer_operation = ai_sum_buffer_INT8, 
)


AI_STATIC_CONST ai_u8 _Slice_1_output_0_axes_data[] = { 2 };
AI_ARRAY_OBJ_DECLARE(
    _Slice_1_output_0_axes, AI_ARRAY_FORMAT_U8,
    _Slice_1_output_0_axes_data, _Slice_1_output_0_axes_data, 1, AI_STATIC_CONST)

AI_STATIC_CONST ai_i16 _Slice_1_output_0_starts_data[] = { 256 };
AI_ARRAY_OBJ_DECLARE(
    _Slice_1_output_0_starts, AI_ARRAY_FORMAT_S16,
    _Slice_1_output_0_starts_data, _Slice_1_output_0_starts_data, 1, AI_STATIC_CONST)

AI_STATIC_CONST ai_i16 _Slice_1_output_0_ends_data[] = { 512 };
AI_ARRAY_OBJ_DECLARE(
    _Slice_1_output_0_ends, AI_ARRAY_FORMAT_S16,
    _Slice_1_output_0_ends_data, _Slice_1_output_0_ends_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _Slice_1_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_gen_masks_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_Slice_1_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _Slice_1_output_0_layer, 315,
  SLICE_TYPE, 0x0, NULL,
  slice, forward_slice,
  &_Slice_1_output_0_chain,
  NULL, &_Slice_1_output_0_layer, AI_STATIC, 
  .axes = &_Slice_1_output_0_axes, 
  .starts = &_Slice_1_output_0_starts, 
  .ends = &_Slice_1_output_0_ends, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _Mul_1_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_encoder_Conv_output_0_0_0__Mul_output_0_conversion_output, &_activation_1_Sigmoid_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_Mul_1_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _Mul_1_output_0_layer, 319,
  ELTWISE_TYPE, 0x0, NULL,
  eltwise, forward_eltwise,
  &_Mul_1_output_0_chain,
  NULL, &_Mul_1_output_0_layer, AI_STATIC, 
  .operation = ai_mul_f32, 
  .buffer_operation = ai_mul_buffer_f32, 
)


AI_STATIC_CONST ai_float _decoder_1_ConvTranspose_output_0_upsample_scales_data[] = { 8, 1.0, 1.0, 1.0 };
AI_ARRAY_OBJ_DECLARE(
    _decoder_1_ConvTranspose_output_0_upsample_scales, AI_ARRAY_FORMAT_FLOAT,
    _decoder_1_ConvTranspose_output_0_upsample_scales_data, _decoder_1_ConvTranspose_output_0_upsample_scales_data, 4, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_upsample_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_1_ConvTranspose_output_0_upsample_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_upsample_layer, 325,
  UPSAMPLE_TYPE, 0x0, NULL,
  upsample, forward_upsample_zeros_is8os8,
  &_decoder_1_ConvTranspose_output_0_upsample_chain,
  NULL, &_decoder_1_ConvTranspose_output_0_upsample_layer, AI_STATIC, 
  .scales = &_decoder_1_ConvTranspose_output_0_upsample_scales, 
  .center = false, 
  .mode = AI_UPSAMPLE_ZEROS, 
  .nearest_mode = AI_ROUND_PREFER_CEIL, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_1_ConvTranspose_output_0_upsample_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_1_ConvTranspose_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 3, &_decoder_1_ConvTranspose_output_0_weights, &_decoder_1_ConvTranspose_output_0_bias, NULL),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_1_ConvTranspose_output_0_scratch0)
)

AI_LAYER_OBJ_DECLARE(
  _decoder_1_ConvTranspose_output_0_layer, 325,
  CONV2D_TYPE, 0x0, NULL,
  conv2d, forward_conv2d_integer_SSSA,
  &_decoder_1_ConvTranspose_output_0_chain,
  NULL, &_decoder_1_ConvTranspose_output_0_layer, AI_STATIC, 
  .groups = 1, 
  .filter_stride = AI_SHAPE_2D_INIT(1, 1), 
  .dilation = AI_SHAPE_2D_INIT(1, 1), 
  .filter_pad = AI_SHAPE_INIT(4, 15, 0, 15, 0), 
  .in_ch_format = AI_LAYER_FORMAT_CHANNEL_LAST_SAME, 
  .out_ch_format = AI_LAYER_FORMAT_CHANNEL_LAST_VALID, 
)


AI_STATIC_CONST ai_u8 _Slice_output_0_axes_data[] = { 2 };
AI_ARRAY_OBJ_DECLARE(
    _Slice_output_0_axes, AI_ARRAY_FORMAT_U8,
    _Slice_output_0_axes_data, _Slice_output_0_axes_data, 1, AI_STATIC_CONST)

AI_STATIC_CONST ai_i16 _Slice_output_0_starts_data[] = { 0 };
AI_ARRAY_OBJ_DECLARE(
    _Slice_output_0_starts, AI_ARRAY_FORMAT_S16,
    _Slice_output_0_starts_data, _Slice_output_0_starts_data, 1, AI_STATIC_CONST)

AI_STATIC_CONST ai_i16 _Slice_output_0_ends_data[] = { 256 };
AI_ARRAY_OBJ_DECLARE(
    _Slice_output_0_ends, AI_ARRAY_FORMAT_S16,
    _Slice_output_0_ends_data, _Slice_output_0_ends_data, 1, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _Slice_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_gen_masks_Conv_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_Slice_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _Slice_output_0_layer, 314,
  SLICE_TYPE, 0x0, NULL,
  slice, forward_slice,
  &_Slice_output_0_chain,
  NULL, &_Slice_output_0_layer, AI_STATIC, 
  .axes = &_Slice_output_0_axes, 
  .starts = &_Slice_output_0_starts, 
  .ends = &_Slice_output_0_ends, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _Mul_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 2, &_encoder_Conv_output_0_0_0__Mul_output_0_conversion_output, &_activation_Sigmoid_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_Mul_output_0_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _Mul_output_0_layer, 318,
  ELTWISE_TYPE, 0x0, NULL,
  eltwise, forward_eltwise,
  &_Mul_output_0_chain,
  NULL, &_Mul_output_0_layer, AI_STATIC, 
  .operation = ai_mul_f32, 
  .buffer_operation = ai_mul_buffer_f32, 
)


AI_STATIC_CONST ai_float _decoder_ConvTranspose_output_0_upsample_scales_data[] = { 8, 1.0, 1.0, 1.0 };
AI_ARRAY_OBJ_DECLARE(
    _decoder_ConvTranspose_output_0_upsample_scales, AI_ARRAY_FORMAT_FLOAT,
    _decoder_ConvTranspose_output_0_upsample_scales_data, _decoder_ConvTranspose_output_0_upsample_scales_data, 4, AI_STATIC_CONST)
AI_TENSOR_CHAIN_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_upsample_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_ConvTranspose_output_0_upsample_output),
  AI_TENSOR_LIST_OBJ_EMPTY,
  AI_TENSOR_LIST_OBJ_EMPTY
)

AI_LAYER_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_upsample_layer, 324,
  UPSAMPLE_TYPE, 0x0, NULL,
  upsample, forward_upsample_zeros_is8os8,
  &_decoder_ConvTranspose_output_0_upsample_chain,
  NULL, &_decoder_ConvTranspose_output_0_upsample_layer, AI_STATIC, 
  .scales = &_decoder_ConvTranspose_output_0_upsample_scales, 
  .center = false, 
  .mode = AI_UPSAMPLE_ZEROS, 
  .nearest_mode = AI_ROUND_PREFER_CEIL, 
)

AI_TENSOR_CHAIN_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_chain, AI_STATIC_CONST, 4,
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_ConvTranspose_output_0_upsample_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_ConvTranspose_output_0_output),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 3, &_decoder_1_ConvTranspose_output_0_weights, &_decoder_1_ConvTranspose_output_0_bias, NULL),
  AI_TENSOR_LIST_OBJ_INIT(AI_FLAG_NONE, 1, &_decoder_ConvTranspose_output_0_scratch0)
)

AI_LAYER_OBJ_DECLARE(
  _decoder_ConvTranspose_output_0_layer, 324,
  CONV2D_TYPE, 0x0, NULL,
  conv2d, forward_conv2d_integer_SSSA,
  &_decoder_ConvTranspose_output_0_chain,
  NULL, &_decoder_ConvTranspose_output_0_layer, AI_STATIC, 
  .groups = 1, 
  .filter_stride = AI_SHAPE_2D_INIT(1, 1), 
  .dilation = AI_SHAPE_2D_INIT(1, 1), 
  .filter_pad = AI_SHAPE_INIT(4, 15, 0, 15, 0), 
  .in_ch_format = AI_LAYER_FORMAT_CHANNEL_LAST_SAME, 
  .out_ch_format = AI_LAYER_FORMAT_CHANNEL_LAST_VALID, 
)
/**  Hybrid layers declarations section  *************************************/
void forward_lite_nl_integer__separation_separation_0_separation_0_0_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_0_separation_0_0_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_0_separation_0_0_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(104, 1, { _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_0_separation_0_0_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(104, 1, { _separation_separation_0_separation_0_0_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_0_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _BottleN_S_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1405056);
  _BottleN_S_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1405056);
  _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470080);
  _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470080);
  _separation_separation_0_separation_0_0_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470080);
  _separation_separation_0_separation_0_0_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470080);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(113, 2, { _BottleN_S_Conv_output_0_output.data->data,_separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_0_separation_0_0_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(113, 1, { _separation_separation_0_separation_0_0_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_0_separation_0_1_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1339776);
  _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1339776);
  _separation_separation_0_separation_0_1_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1339776);
  _separation_separation_0_separation_0_1_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1339776);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(119, 1, { _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_0_separation_0_1_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(119, 1, { _separation_separation_0_separation_0_1_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_1_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_0_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470080);
  _separation_separation_0_separation_0_0_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470080);
  _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1082240);
  _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1082240);
  _separation_separation_0_separation_0_1_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_1_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(128, 2, { _separation_separation_0_separation_0_0_Add_output_0_output.data->data,_separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_0_separation_0_1_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(128, 1, { _separation_separation_0_separation_0_1_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_0_separation_0_2_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_0_separation_0_2_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_0_separation_0_2_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(134, 1, { _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_0_separation_0_2_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(134, 1, { _separation_separation_0_separation_0_2_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_2_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_1_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_1_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1209344);
  _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1209344);
  _separation_separation_0_separation_0_2_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_0_separation_0_2_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(143, 2, { _separation_separation_0_separation_0_1_Add_output_0_output.data->data,_separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_0_separation_0_2_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(143, 1, { _separation_separation_0_separation_0_2_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_0_separation_0_3_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_0_separation_0_3_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1407104);
  _separation_separation_0_separation_0_3_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1407104);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(149, 1, { _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_0_separation_0_3_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(149, 1, { _separation_separation_0_separation_0_3_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_3_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_2_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_0_separation_0_2_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1141376);
  _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1141376);
  _separation_separation_0_separation_0_3_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_3_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(158, 2, { _separation_separation_0_separation_0_2_Add_output_0_output.data->data,_separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_0_separation_0_3_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(158, 1, { _separation_separation_0_separation_0_3_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_0_separation_0_4_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_0_separation_0_4_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_0_separation_0_4_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(164, 1, { _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_0_separation_0_4_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(164, 1, { _separation_separation_0_separation_0_4_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_4_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_3_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_3_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1197056);
  _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1197056);
  _separation_separation_0_separation_0_4_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_0_separation_0_4_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(173, 2, { _separation_separation_0_separation_0_3_Add_output_0_output.data->data,_separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_0_separation_0_4_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(173, 1, { _separation_separation_0_separation_0_4_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_0_separation_0_5_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_0_separation_0_5_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1407104);
  _separation_separation_0_separation_0_5_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1407104);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(179, 1, { _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_0_separation_0_5_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(179, 1, { _separation_separation_0_separation_0_5_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_5_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_4_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_0_separation_0_4_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1116800);
  _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1116800);
  _separation_separation_0_separation_0_5_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_5_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(188, 2, { _separation_separation_0_separation_0_4_Add_output_0_output.data->data,_separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_0_separation_0_5_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(188, 1, { _separation_separation_0_separation_0_5_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_0_separation_0_6_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_0_separation_0_6_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_0_separation_0_6_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(194, 1, { _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_0_separation_0_6_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(194, 1, { _separation_separation_0_separation_0_6_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_6_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_5_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_5_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1147904);
  _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1147904);
  _separation_separation_0_separation_0_6_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1016320);
  _separation_separation_0_separation_0_6_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1016320);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(203, 2, { _separation_separation_0_separation_0_5_Add_output_0_output.data->data,_separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_0_separation_0_6_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(203, 1, { _separation_separation_0_separation_0_6_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_1_separation_1_0_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1080192);
  _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1080192);
  _separation_separation_1_separation_1_0_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1207936);
  _separation_separation_1_separation_1_0_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1207936);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(209, 1, { _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_1_separation_1_0_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(209, 1, { _separation_separation_1_separation_1_0_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_0_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_0_separation_0_6_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1016320);
  _separation_separation_0_separation_0_6_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1016320);
  _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1207936);
  _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1207936);
  _separation_separation_1_separation_1_0_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_0_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(218, 2, { _separation_separation_0_separation_0_6_Add_output_0_output.data->data,_separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_1_separation_1_0_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(218, 1, { _separation_separation_1_separation_1_0_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_1_separation_1_1_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_1_separation_1_1_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_1_separation_1_1_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(224, 1, { _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_1_separation_1_1_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(224, 1, { _separation_separation_1_separation_1_1_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_1_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_0_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_0_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1018368);
  _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1018368);
  _separation_separation_1_separation_1_1_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_1_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(233, 2, { _separation_separation_1_separation_1_0_Add_output_0_output.data->data,_separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_1_separation_1_1_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(233, 1, { _separation_separation_1_separation_1_1_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_1_separation_1_2_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_1_separation_1_2_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1407104);
  _separation_separation_1_separation_1_2_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1407104);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(239, 1, { _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_1_separation_1_2_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(239, 1, { _separation_separation_1_separation_1_2_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_2_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_1_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_1_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1145472);
  _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1145472);
  _separation_separation_1_separation_1_2_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_2_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(248, 2, { _separation_separation_1_separation_1_1_Add_output_0_output.data->data,_separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_1_separation_1_2_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(248, 1, { _separation_separation_1_separation_1_2_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_1_separation_1_3_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_1_separation_1_3_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_1_separation_1_3_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(254, 1, { _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_1_separation_1_3_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(254, 1, { _separation_separation_1_separation_1_3_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_3_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_2_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_2_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1205248);
  _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1205248);
  _separation_separation_1_separation_1_3_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_3_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(263, 2, { _separation_separation_1_separation_1_2_Add_output_0_output.data->data,_separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_1_separation_1_3_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(263, 1, { _separation_separation_1_separation_1_3_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_1_separation_1_4_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 955008);
  _separation_separation_1_separation_1_4_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1407104);
  _separation_separation_1_separation_1_4_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1407104);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(269, 1, { _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_1_separation_1_4_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(269, 1, { _separation_separation_1_separation_1_4_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_4_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_3_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_3_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1133184);
  _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1133184);
  _separation_separation_1_separation_1_4_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_4_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(278, 2, { _separation_separation_1_separation_1_3_Add_output_0_output.data->data,_separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_1_separation_1_4_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(278, 1, { _separation_separation_1_separation_1_4_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_1_separation_1_5_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1018880);
  _separation_separation_1_separation_1_5_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_1_separation_1_5_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(284, 1, { _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_1_separation_1_5_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(284, 1, { _separation_separation_1_separation_1_5_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_5_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_4_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_4_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 952448);
  _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1180672);
  _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1180672);
  _separation_separation_1_separation_1_5_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_5_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(293, 2, { _separation_separation_1_separation_1_4_Add_output_0_output.data->data,_separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_1_separation_1_5_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(293, 1, { _separation_separation_1_separation_1_5_Add_output_0_output.data->data});
}
void forward_lite_nl_integer__separation_separation_1_separation_1_6_act_Clip_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1404544);
  _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1404544);
  _separation_separation_1_separation_1_6_act_Clip_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1404544);
  _separation_separation_1_separation_1_6_act_Clip_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1404544);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(299, 1, { _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_output.data->data});
  forward_nl_integer(&_separation_separation_1_separation_1_6_act_Clip_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(299, 1, { _separation_separation_1_separation_1_6_act_Clip_output_0_output.data->data});
}
void forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_6_Add_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _separation_separation_1_separation_1_5_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_5_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1534848);
  _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _separation_separation_1_separation_1_6_Add_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 951680);
  _separation_separation_1_separation_1_6_Add_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 951680);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(308, 2, { _separation_separation_1_separation_1_5_Add_output_0_output.data->data,_separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_output.data->data});
  forward_eltwise_integer_INT8(&_separation_separation_1_separation_1_6_Add_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(308, 1, { _separation_separation_1_separation_1_6_Add_output_0_output.data->data});
}
void forward_lite_slice__Slice_1_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _gen_masks_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1020160);
  _gen_masks_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1020160);
  _Slice_1_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 892416);
  _Slice_1_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 892416);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(315, 1, { _gen_masks_Conv_output_0_output.data->data});
  forward_slice(&_Slice_1_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(315, 1, { _Slice_1_output_0_output.data->data});
}
void forward_lite_eltwise__Mul_1_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output_array.data = AI_PTR(net_ctx->_activations[0] + 1598720);
  _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1598720);
  _activation_1_Sigmoid_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 509184);
  _activation_1_Sigmoid_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 509184);
  _Mul_1_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 509184);
  _Mul_1_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 509184);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(319, 2, { _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output.data->data,_activation_1_Sigmoid_output_0_output.data->data});
  forward_eltwise(&_Mul_1_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(319, 1, { _Mul_1_output_0_output.data->data});
}
void forward_lite_upsample_zeros_is8os8__decoder_1_ConvTranspose_output_0_upsample(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output_array.data = AI_PTR(net_ctx->_activations[0] + 1470976);
  _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1470976);
  _decoder_1_ConvTranspose_output_0_upsample_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  _decoder_1_ConvTranspose_output_0_upsample_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(325, 1, { _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_output.data->data});
  forward_upsample_zeros_is8os8(&_decoder_1_ConvTranspose_output_0_upsample_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(325, 1, { _decoder_1_ConvTranspose_output_0_upsample_output.data->data});
}
void forward_lite_conv2d_integer_SSSA__decoder_1_ConvTranspose_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _decoder_1_ConvTranspose_output_0_upsample_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  _decoder_1_ConvTranspose_output_0_upsample_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _decoder_1_ConvTranspose_output_0_weights_array.data = AI_PTR(net_ctx->_weights[0] + 1097728);
  _decoder_1_ConvTranspose_output_0_weights_array.data_start = AI_PTR(net_ctx->_weights[0] + 1097728);
  _decoder_1_ConvTranspose_output_0_bias_array.data = AI_PTR(net_ctx->_weights[0] + 1101824);
  _decoder_1_ConvTranspose_output_0_bias_array.data_start = AI_PTR(net_ctx->_weights[0] + 1101824);
  _decoder_1_ConvTranspose_output_0_scratch0_array.data = AI_PTR(net_ctx->_activations[0] + 1275648);
  _decoder_1_ConvTranspose_output_0_scratch0_array.data_start = AI_PTR(net_ctx->_activations[0] + 1275648);
  _decoder_1_ConvTranspose_output_0_output_array.data = AI_PTR(net_ctx->_outputs[1] + 0);
  _decoder_1_ConvTranspose_output_0_output_array.data_start = AI_PTR(net_ctx->_outputs[1] + 0);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(325, 1, { _decoder_1_ConvTranspose_output_0_upsample_output.data->data});
  forward_conv2d_integer_SSSA(&_decoder_1_ConvTranspose_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(325, 1, { _decoder_1_ConvTranspose_output_0_output.data->data});
}
void forward_lite_slice__Slice_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _gen_masks_Conv_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 1020160);
  _gen_masks_Conv_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1020160);
  _Slice_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  _Slice_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(314, 1, { _gen_masks_Conv_output_0_output.data->data});
  forward_slice(&_Slice_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(314, 1, { _Slice_output_0_output.data->data});
}
void forward_lite_eltwise__Mul_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output_array.data = AI_PTR(net_ctx->_activations[0] + 1598720);
  _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1598720);
  _activation_Sigmoid_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 638720);
  _activation_Sigmoid_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 638720);
  _Mul_output_0_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  _Mul_output_0_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(318, 2, { _encoder_Conv_output_0_0_0__Mul_output_0_conversion_output.data->data,_activation_Sigmoid_output_0_output.data->data});
  forward_eltwise(&_Mul_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(318, 1, { _Mul_output_0_output.data->data});
}
void forward_lite_upsample_zeros_is8os8__decoder_ConvTranspose_output_0_upsample(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output_array.data = AI_PTR(net_ctx->_activations[0] + 1169412);
  _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 1169412);
  _decoder_ConvTranspose_output_0_upsample_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  _decoder_ConvTranspose_output_0_upsample_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(324, 1, { _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_output.data->data});
  forward_upsample_zeros_is8os8(&_decoder_ConvTranspose_output_0_upsample_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(324, 1, { _decoder_ConvTranspose_output_0_upsample_output.data->data});
}
void forward_lite_conv2d_integer_SSSA__decoder_ConvTranspose_output_0(_stai_streaming_dprnn_int8_stateful_qdq_context* net_ctx)
{
  _decoder_ConvTranspose_output_0_upsample_output_array.data = AI_PTR(net_ctx->_activations[0] + 0);
  _decoder_ConvTranspose_output_0_upsample_output_array.data_start = AI_PTR(net_ctx->_activations[0] + 0);
  _decoder_1_ConvTranspose_output_0_weights_array.data = AI_PTR(net_ctx->_weights[0] + 1097728);
  _decoder_1_ConvTranspose_output_0_weights_array.data_start = AI_PTR(net_ctx->_weights[0] + 1097728);
  _decoder_1_ConvTranspose_output_0_bias_array.data = AI_PTR(net_ctx->_weights[0] + 1101824);
  _decoder_1_ConvTranspose_output_0_bias_array.data_start = AI_PTR(net_ctx->_weights[0] + 1101824);
  _decoder_ConvTranspose_output_0_scratch0_array.data = AI_PTR(net_ctx->_activations[0] + 1020160);
  _decoder_ConvTranspose_output_0_scratch0_array.data_start = AI_PTR(net_ctx->_activations[0] + 1020160);
  _decoder_ConvTranspose_output_0_output_array.data = AI_PTR(net_ctx->_outputs[0] + 0);
  _decoder_ConvTranspose_output_0_output_array.data_start = AI_PTR(net_ctx->_outputs[0] + 0);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(324, 1, { _decoder_ConvTranspose_output_0_upsample_output.data->data});
  forward_conv2d_integer_SSSA(&_decoder_ConvTranspose_output_0_layer);
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(324, 1, { _decoder_ConvTranspose_output_0_output.data->data});
}

/*****************************************************************************/


static const ai_u16 _encoder_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _encoder_Conv_output_0_t_in_0_shape_h_const_u16 = 4000;
static const ai_u16 _encoder_Conv_output_0_t_in_0_shape_ch_const_u16 = 1;
static const ai_u16 _encoder_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _encoder_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _encoder_Conv_output_0_t_weight_0_shape_h_const_u16 = 16;
static const ai_u16 _encoder_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _encoder_Conv_output_0_l_stride_0_const_u16 = 8;
static const ai_i32 _encoder_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _encoder_Conv_output_0_l_pad_H_0_const_s32 = 0;
static const ai_i8 _encoder_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _encoder_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _encoder_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.0075738993473351f;
static const ai_float _encoder_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.0061127739027142525f;
static const ai_float _encoder_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.002781936898827553f, 0.0003541297628544271f, 0.0003127998788841069f, 0.0007020569173619151f, 0.0016591938911005855f, 0.0016995534533634782f, 0.0008476285147480667f, 0.0010177335934713483f, 0.0006728057051077485f, 0.0001882582437247038f, 0.0024851954076439142f, 0.0022611015010625124f, 0.004181071650236845f, 0.0001340419112239033f, 0.0008876385982148349f, 0.004005518741905689f, 0.0012633587466552854f, 0.003519776975736022f, 0.00016792262613307685f, 0.0011277578305453062f, 0.001208087196573615f, 0.002863063709810376f, 0.0006236513145267963f, 0.0016985040856525302f, 0.0010728184133768082f, 0.001266409526579082f, 0.0039118570275604725f, 0.00015226622053887695f, 0.0007089631981216371f, 0.0011640222510322928f, 0.00013452835264615715f, 0.0005823739338666201f, 0.00014772896247450262f, 0.0009543257765471935f, 0.00022739921405445784f, 0.00018420252308715135f, 0.0002993740199599415f, 0.0002144974860129878f, 0.0015727864811196923f, 0.00015292858006432652f, 0.00020482666150201112f, 0.0005509632173925638f, 0.00018706030095927417f, 0.001482957974076271f, 0.0006924381013959646f, 0.003942864015698433f, 0.002510449616238475f, 0.0001085809781216085f, 0.0005910461186431348f, 0.00033345940755680203f, 0.0007803280605003238f, 0.00016933192091528326f, 0.0002146435435861349f, 0.002079915953800082f, 0.0014455532655119896f, 0.00012829685874748975f, 0.0014814574969932437f, 0.0002802428207360208f, 0.0031884002964943647f, 0.0005523773725144565f, 0.0010497861076146364f, 0.0003257610369473696f, 0.0002217319270130247f, 0.0039061130955815315f, 0.00015778942906763405f, 0.0025905538350343704f, 0.00028543893131427467f, 0.00024994960404001176f, 0.00044928165152668953f, 0.0007615466602146626f, 0.0011948562460020185f, 0.00017283130728174f, 0.0027494693640619516f, 0.0017441216623410583f, 0.0005803380045108497f, 0.002495058812201023f, 0.0003372860956005752f, 0.0009682707022875547f, 0.00431649386882782f, 0.000843568705022335f, 0.002231983235105872f, 0.000991657143458724f, 0.00022588159481529146f, 0.00016952655278146267f, 0.001888261060230434f, 0.0011919995304197073f, 0.0007966826669871807f, 0.00025203177938237786f, 0.0015478037530556321f, 0.0007619311800226569f, 0.0027648780960589647f, 0.00243525137193501f, 7.674720836803317e-05f, 0.0018346058204770088f, 0.00013454344298224896f, 0.0003905722696799785f, 0.0005195457488298416f, 0.001977587351575494f, 0.0026900952216237783f, 0.0009278717916458845f, 0.000660666439216584f, 0.0021255819592624903f, 0.0013882500352337956f, 0.00048288473044522107f, 0.002348968992009759f, 0.001956472173333168f, 0.002054569311439991f, 0.000861366861499846f, 0.0041738031432032585f, 0.00013946245599072427f, 0.0002776547335088253f, 0.0012249776627868414f, 0.0019134734757244587f, 0.0008120674174278975f, 0.0021559931337833405f, 0.00014888326404616237f, 0.00031731382478028536f, 0.001692151534371078f, 0.0006412159418687224f, 0.0009993162238970399f, 0.00020892758038826287f, 0.0002065106964437291f, 0.0010560526279732585f, 0.0011900162789970636f, 0.0005634631961584091f, 0.004849180579185486f, 0.00019551021978259087f, 0.00019076881289947778f, 0.0015337616205215454f, 0.0011251565301790833f, 0.0007200982072390616f, 0.0017955262446776032f, 0.0019034320721402764f, 0.00016327090270351619f, 0.0001919832720886916f, 0.0036724277306348085f, 0.001285049133002758f, 0.003881453536450863f, 0.0002299093030160293f, 0.0006153990398161113f, 0.001247329986654222f, 0.0006692903698422015f, 0.0009835883975028992f, 0.00024111269158311188f, 0.0034797382541000843f, 0.0004428185347933322f, 0.0011641256278380752f, 0.0006515230052173138f, 0.002301599830389023f, 0.000567107810638845f, 0.0034571122378110886f, 0.0007400515023618937f, 0.002022752771154046f, 0.00024056994880083948f, 0.0021145441569387913f, 0.002910695504397154f, 0.00012642213550861925f, 0.00015921574959065765f, 0.0005291037377901375f, 0.0008186158374883235f, 0.002712392946705222f, 0.00017966717132367194f, 0.00025538462796248496f, 0.0024408588651567698f, 0.00013955279428046197f, 0.0007083676173351705f, 0.0025517025496810675f, 0.00019781604351010174f, 0.0024376760702580214f, 0.003005644539371133f, 0.0020394197199493647f, 0.00018819249817170203f, 0.003515413263812661f, 0.00038189752376638353f, 0.0008517125970683992f, 0.001023809309117496f, 0.0010957528138533235f, 0.0011230955133214593f, 0.0002151522639906034f, 0.00026210438227280974f, 0.0014751791022717953f, 0.0018314607441425323f, 0.0002239858586108312f, 0.0003126031078863889f, 0.00016301870346069336f, 0.0012249111896380782f, 0.0022049671970307827f, 0.00014640626613982022f, 0.0001237069081980735f, 0.00015053563402034342f, 0.0010312778176739812f, 0.002353840973228216f, 0.0006763268611393869f, 0.0008931533666327596f, 0.0006924167391844094f, 0.0001948281715158373f, 0.0003105554496869445f, 0.0008631933014839888f, 0.002971088280901313f, 0.0016855557914823294f, 0.0004204777651466429f, 0.0008458058000542223f, 0.0012235238682478666f, 0.003757213242352009f, 0.0007361171301454306f, 0.0010022975038737059f, 0.003385021351277828f, 0.0035075205378234386f, 0.0027801229152828455f, 9.045314800459892e-05f, 0.0005814853357151151f, 0.0011443763505667448f, 0.002396611263975501f, 0.000568422838114202f, 0.00019724847516044974f, 0.003523841267451644f, 0.00021042319713160396f, 0.0010033127618953586f, 0.0005746293463744223f, 0.0002155955007765442f, 0.003479392733424902f, 0.00021378864767029881f, 0.00036059450940229f, 0.0002653901756275445f, 0.0002326824760530144f, 0.00011587476183194667f, 0.001963760005310178f, 0.00044493903988040984f, 0.0017535898368805647f, 0.00041754086851142347f, 0.00014652278332505375f, 0.00015260835061781108f, 0.0022194364573806524f, 0.0014342323411256075f, 0.0001633258507354185f, 0.0001434119913028553f, 0.002364360960200429f, 0.0003303477424196899f, 0.00027923809830099344f, 0.0013082103105261922f, 0.0002461561234667897f, 0.00045311759458854795f, 0.0002907348098233342f, 0.00024366311845369637f, 0.0016094010788947344f, 0.001786196487955749f, 0.00168430816847831f, 0.00042065855814144015f, 0.00022887156228534877f, 0.00017656970885582268f, 0.000244898401433602f, 0.00018881242431234568f, 0.0007488608825951815f, 0.0016027817036956549f, 0.0006298799416981637f, 0.00013500629574991763f);
static const ai_layer_format_type _encoder_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _encoder_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _encoder_Conv_output_0_t_out_0_shape_h_const_u16 = 499;

static const ai_u32 _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.0061127739027142525f;
static const ai_i8 _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u16 _BottleN_S_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _BottleN_S_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _BottleN_S_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _BottleN_S_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _BottleN_S_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _BottleN_S_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _BottleN_S_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _BottleN_S_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _BottleN_S_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _BottleN_S_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _BottleN_S_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.0061127739027142525f;
static const ai_float _BottleN_S_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.023487649857997894f;
static const ai_float _BottleN_S_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.006375965196639299f, 0.003781919600442052f, 0.003730679163709283f, 0.00501349987462163f, 0.006379446480423212f, 0.0040351334027945995f, 0.004636453464627266f, 0.00786424707621336f, 0.005955031141638756f, 0.008130471222102642f, 0.004936120938509703f, 0.005133028607815504f, 0.006958190817385912f, 0.00348897953517735f, 0.006381035316735506f, 0.0035868410486727953f, 0.0038265767507255077f, 0.004289396107196808f, 0.004683308303356171f, 0.003929011523723602f, 0.002942189807072282f, 0.0038787873927503824f, 0.007848083041608334f, 0.008623965084552765f, 0.008126321248710155f, 0.005742487497627735f, 0.007696874905377626f, 0.00531657924875617f, 0.004037943668663502f, 0.007304977625608444f, 0.007801208179444075f, 0.006278210785239935f, 0.002710717497393489f, 0.006592884659767151f, 0.008553656749427319f, 0.0077769081108272076f, 0.006439512129873037f, 0.005264648701995611f, 0.009488663636147976f, 0.006247611250728369f, 0.00654987059533596f, 0.007542033214122057f, 0.0041477270424366f, 0.00626243045553565f, 0.005214625969529152f, 0.007855186238884926f, 0.005618090741336346f, 0.005494656506925821f, 0.009625467471778393f, 0.008783186785876751f, 0.005920021329075098f, 0.0032714016269892454f, 0.00613371143117547f, 0.0045095812529325485f, 0.005104672163724899f, 0.0029523498378694057f, 0.012743588536977768f, 0.006244387943297625f, 0.0040648397989571095f, 0.004766413941979408f, 0.006600128021091223f, 0.0052863964810967445f, 0.004076393321156502f, 0.007762301247566938f, 0.0045664310455322266f, 0.006332907360047102f, 0.007548270747065544f, 0.00640608137473464f, 0.007991448044776917f, 0.0027753838803619146f, 0.0041373795829713345f, 0.006665784399956465f, 0.00832725316286087f, 0.004500184208154678f, 0.006735756061971188f, 0.006615375634282827f, 0.005376490298658609f, 0.006357734091579914f, 0.005014445167034864f, 0.00783869344741106f, 0.005500246770679951f, 0.00354742631316185f, 0.004566861316561699f, 0.004590549506247044f, 0.01325176376849413f, 0.004826226271688938f, 0.008163128979504108f, 0.00315553299151361f, 0.011465419083833694f, 0.004517711699008942f, 0.007608384825289249f, 0.008357725106179714f, 0.0054190680384635925f, 0.0038706492632627487f, 0.012174253351986408f, 0.0054540978744626045f, 0.0048179617151618f, 0.007964897900819778f, 0.005114410072565079f, 0.016896067187190056f, 0.006248172838240862f, 0.005558433011174202f, 0.005944686941802502f, 0.0048139565624296665f, 0.008651523850858212f, 0.01120942272245884f, 0.004156018607318401f, 0.005053222645074129f, 0.006414934527128935f, 0.008442225866019726f, 0.0030086489859968424f, 0.009263964369893074f, 0.004425769671797752f, 0.0027326452545821667f, 0.009491248056292534f, 0.00474028754979372f, 0.00258177169598639f, 0.009328500367701054f, 0.00319110625423491f, 0.005285249557346106f, 0.005922696087509394f, 0.006093441508710384f, 0.009038097225129604f, 0.004517367575317621f, 0.003626760561019182f, 0.005033088382333517f, 0.005357549525797367f, 0.009047281928360462f);
static const ai_layer_format_type _BottleN_S_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _BottleN_S_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _BottleN_S_Conv_output_0_t_out_0_shape_h_const_u16 = 499;

static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.023487649857997894f;
static const ai_float _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.10306362807750702f;
static const ai_float _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0030511347576975822f, 0.0024768400471657515f, 0.004250659607350826f, 0.0025512201245874166f, 0.002732707653194666f, 0.0020783215295523405f, 0.0025967219844460487f, 0.002909128088504076f, 0.00244361674413085f, 0.003768867813050747f, 0.0024839062243700027f, 0.0030650647822767496f, 0.002843576716259122f, 0.0035671971272677183f, 0.0032317875884473324f, 0.003955017775297165f, 0.0025298052933067083f, 0.0029478229116648436f, 0.002494440646842122f, 0.0031360904686152935f, 0.004501217510551214f, 0.0036174487322568893f, 0.003778959857299924f, 0.0027412371709942818f, 0.0036337708588689566f, 0.006573980208486319f, 0.0032016609329730272f, 0.0031468139495700598f, 0.002273558871820569f, 0.0027232663705945015f, 0.003431342076510191f, 0.0032587053719908f, 0.002448837272822857f, 0.0028925559017807245f, 0.0026191577780991793f, 0.0032757262233644724f, 0.0029081508982926607f, 0.0025951815769076347f, 0.0019665511790663004f, 0.0029607792384922504f, 0.0029200627468526363f, 0.002508393255993724f, 0.0024598443415015936f, 0.00286856759339571f, 0.0026385500095784664f, 0.002747666323557496f, 0.0035316073335707188f, 0.002942258957773447f, 0.003098958870396018f, 0.002907864283770323f, 0.003531151916831732f, 0.0029815405141562223f, 0.0035038995556533337f, 0.004509459715336561f, 0.002817984204739332f, 0.0030154625419527292f, 0.005025823134928942f, 0.002499112393707037f, 0.002472087973728776f, 0.0027133473195135593f, 0.002786065684631467f, 0.0023997193202376366f, 0.0028472328558564186f, 0.003823186969384551f, 0.0033738105557858944f, 0.002874606754630804f, 0.0035283430479466915f, 0.002108735265210271f, 0.003515746211633086f, 0.0021425795275717974f, 0.003945902455598116f, 0.0028492670971900225f, 0.0046048229560256f, 0.003776019671931863f, 0.002152864821255207f, 0.0030375730711966753f, 0.0022071762941777706f, 0.0037259955424815416f, 0.003599726129323244f, 0.0030153838451951742f, 0.002582941437140107f, 0.0029430915601551533f, 0.0025558192282915115f, 0.002582935383543372f, 0.002505864482372999f, 0.004654706455767155f, 0.004092138260602951f, 0.002790320198982954f, 0.002706153318285942f, 0.00393654964864254f, 0.0030864153522998095f, 0.0030877646058797836f, 0.004345071502029896f, 0.002706141909584403f, 0.0024840279947966337f, 0.002674603369086981f, 0.003066736739128828f, 0.0031124332454055548f, 0.003280098782852292f, 0.00290099810808897f, 0.004172757267951965f, 0.002968881279230118f, 0.002873780205845833f, 0.003594703273847699f, 0.0031207578722387552f, 0.0031991894356906414f, 0.003015510505065322f, 0.0033739120699465275f, 0.0036707324907183647f, 0.003999636042863131f, 0.0036124575417488813f, 0.0024597318843007088f, 0.005575318820774555f, 0.0045135002583265305f, 0.00415718462318182f, 0.0024782889522612095f, 0.0028021170292049646f, 0.0025761383585631847f, 0.0017262791516259313f, 0.004826460033655167f, 0.003756192745640874f, 0.0024865535087883472f, 0.0035270322114229202f, 0.0026233841199427843f, 0.003932613413780928f, 0.003991622477769852f, 0.004914130084216595f, 0.003228458808735013f, 0.002859205938875675f, 0.00440018018707633f, 0.0026775302831083536f, 0.0038872333243489265f, 0.0034945278894156218f, 0.003087703138589859f, 0.0038979467935860157f, 0.0023778057657182217f, 0.0034292959608137608f, 0.0026087400037795305f, 0.0028575710020959377f, 0.003750256262719631f, 0.003820373211055994f, 0.0027234856970608234f, 0.0036616651341319084f, 0.00392636563628912f, 0.002858556807041168f, 0.003870547516271472f, 0.002707546344026923f, 0.002940389094874263f, 0.003850618377327919f, 0.003411999437958002f, 0.0023448215797543526f, 0.0031587977427989244f, 0.0035951498430222273f, 0.003537355922162533f, 0.002707150997593999f, 0.002597552491351962f, 0.0049817925319075584f, 0.0031437487341463566f, 0.0033874069340527058f, 0.0025526955723762512f, 0.0029793805442750454f, 0.003030924592167139f, 0.0030782881658524275f, 0.0023296906147152185f, 0.0028975538443773985f, 0.0031692800112068653f, 0.003007355146110058f, 0.002667017048224807f, 0.003450477495789528f, 0.003181131323799491f, 0.003492234740406275f, 0.0026556900702416897f, 0.002518369583413005f, 0.0021973734255880117f, 0.0036517370026558638f, 0.0033297291956841946f, 0.002081892918795347f, 0.0051390184089541435f, 0.0024696020409464836f, 0.003035506699234247f, 0.003483843058347702f, 0.002430313266813755f, 0.002779086586087942f, 0.002807254670187831f, 0.0032919696532189846f, 0.004115773364901543f, 0.002440445823594928f, 0.0038365807849913836f, 0.0037093237042427063f, 0.0026397882029414177f, 0.0025694940704852343f, 0.0026548311579972506f, 0.0022435192950069904f, 0.003083344316110015f, 0.0026245294138789177f, 0.0051022176630795f, 0.0039679184556007385f, 0.00252756429836154f, 0.0018887206679210067f, 0.00260391877964139f, 0.002266156254336238f, 0.0026632072404026985f, 0.002570483600720763f, 0.002962350146844983f, 0.002857169834896922f, 0.0031999126076698303f, 0.0023819131311029196f, 0.0033192147966474295f, 0.00266106310300529f, 0.0032465276308357716f, 0.004734025336802006f, 0.0032982835546135902f, 0.004611470736563206f, 0.0027135354466736317f, 0.0033922377042472363f, 0.002656747354194522f, 0.004197833128273487f, 0.0025350453797727823f, 0.0030657316092401743f, 0.00300856726244092f, 0.0031168567948043346f, 0.003926197532564402f, 0.0036525409668684006f, 0.0041220346465706825f, 0.00487152673304081f, 0.0028307607863098383f, 0.0030997428111732006f, 0.003331089159473777f, 0.003697778796777129f, 0.0031483962666243315f, 0.0029106130823493004f, 0.0022305240854620934f, 0.004884407855570316f, 0.002973808441311121f, 0.0032181553542613983f, 0.0027360115200281143f, 0.0018829324981197715f, 0.002752742264419794f, 0.0032943529076874256f, 0.004982111044228077f, 0.002276723738759756f, 0.0038075668271631002f, 0.003104642266407609f, 0.0028097699396312237f, 0.0036914788652211428f, 0.0032365364022552967f, 0.0021847428288310766f, 0.0026776210870593786f, 0.002418211195617914f, 0.002613720716908574f, 0.003990529105067253f, 0.003551795380190015f, 0.0035051945596933365f, 0.0027677821926772594f, 0.0027921805158257484f, 0.002482271520420909f);
static const ai_layer_format_type _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_shape_h_const_u16 = 3;
static const ai_i32 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.047231242060661316f;
static const ai_float _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.013666926883161068f;
static const ai_float _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0006996796000748873f, 0.0006285710842348635f, 0.000434731860877946f, 0.0005006319843232632f, 0.0003148734977003187f, 0.0004727395426016301f, 0.0006927283247932792f, 0.0009960697498172522f, 0.0007213393691927195f, 0.0013615061761811376f, 0.0011281762272119522f, 0.0011575159151107073f, 0.0010391391115263104f, 0.002252792241051793f, 0.0007109941798262298f, 0.000833221769426018f, 0.0017028894508257508f, 0.0006202483782544732f, 0.00048321846406906843f, 0.0006458619027398527f, 0.0012383699649944901f, 0.0011451896280050278f, 0.0008813189342617989f, 0.0014262630138546228f, 0.0017470696475356817f, 0.0017335005104541779f, 0.001818041317164898f, 0.0009944633347913623f, 0.0008409759611822665f, 0.0015799336833879352f, 0.0007664309814572334f, 0.0008274582214653492f, 0.0009437295375391841f, 0.000654891598969698f, 0.0009490005322732031f, 0.0004012422577943653f, 0.0007277965196408331f, 0.0005015800707042217f, 0.0009759833919815719f, 0.0009702128008939326f, 0.0007574910996481776f, 0.0007908114930614829f, 0.0007339301519095898f, 0.0007686750032007694f, 0.0017821695655584335f, 0.000917449127882719f, 0.0008854273473843932f, 0.0010309084318578243f, 0.0007586727733723819f, 0.0008646702626720071f, 0.001115457504056394f, 0.0016016415320336819f, 0.0007889689295552671f, 0.002224902156740427f, 0.0009487592615187168f, 0.00043948294478468597f, 0.0013413394335657358f, 0.0006802507559768856f, 0.0008194306283257902f, 0.0005498177488334477f, 0.001078250934369862f, 0.0011846140259876847f, 0.0009461004519835114f, 0.0009379223920404911f, 0.001299356808885932f, 0.0006932240794412792f, 0.0013463004725053906f, 0.000838337407913059f, 0.001687498763203621f, 0.0007961939554661512f, 0.0012164032086730003f, 0.0005363860400393605f, 0.0009454356622882187f, 0.0008010550518520176f, 0.0005262285121716559f, 0.0005183537723496556f, 0.0007616451475769281f, 0.0007611240725964308f, 0.0011184661416336894f, 0.0007221133564598858f, 0.0007309650536626577f, 0.0009914861293509603f, 0.0006793785141780972f, 0.0012342882109805942f, 0.0006527984514832497f, 0.0010138240177184343f, 0.0009998042369261384f, 0.001103858114220202f, 0.0007159936940297484f, 0.0010076285107061267f, 0.0004775325069203973f, 0.0008378259371966124f, 0.0009596027666702867f, 0.0008659270242787898f, 0.000878063787240535f, 0.0012193931033834815f, 0.0006909745861776173f, 0.0005836200434714556f, 0.0007847337983548641f, 0.0007847626111470163f, 0.001992992125451565f, 0.0008771598804742098f, 0.0010881603229790926f, 0.000905862485524267f, 0.0006327599403448403f, 0.0005100740818306804f, 0.0011441963724792004f, 0.001004453282803297f, 0.0009195539751090109f, 0.0016449523391202092f, 0.0006827369215898216f, 0.0004886011010967195f, 0.0019065523520112038f, 0.0017428245628252625f, 0.0009689230937510729f, 0.0005213795811869204f, 0.0006738817901350558f, 0.0008134343079291284f, 0.00015907574561424553f, 0.001552998903207481f, 0.0008711504633538425f, 0.0008431343012489378f, 0.0017824993701651692f, 0.0005563344457186759f, 0.0013406653888523579f, 0.0007637249073013663f, 0.0008923315326683223f, 0.0007962988456711173f, 0.0011052158661186695f, 0.0021852573845535517f, 0.0009583297651261091f, 0.0009445682517252862f, 0.0010594173800200224f, 0.0007215116056613624f, 0.0007238790858536959f, 0.0006532418774440885f, 0.0005426075658760965f, 0.000757620669901371f, 0.0009306417778134346f, 0.0010743930470198393f, 0.0018057702109217644f, 0.0005658561130985618f, 0.0016579745570197701f, 0.0006114491261541843f, 0.00046429858775809407f, 0.0018374589271843433f, 0.0007614352507516742f, 0.0011855853954330087f, 0.0010325168259441853f, 0.0006833240040577948f, 0.0004626978770829737f, 0.0009516976424492896f, 0.0005578396958298981f, 0.0013584803091362119f, 0.0005714232102036476f, 0.0006738462834618986f, 0.0014116374077275395f, 0.000913367373868823f, 0.000993071123957634f, 0.0010886030504480004f, 0.0010373636614531279f, 0.002170321997255087f, 0.0006824882002547383f, 0.0006424908642657101f, 0.0008949574548751116f, 0.00036848930176347494f, 0.000543211295735091f, 0.0008571530925109982f, 0.0009756731451489031f, 0.0003955212887376547f, 0.0020253739785403013f, 0.0005382898962125182f, 0.0005063642165623605f, 0.0005786906694993377f, 0.0009800317930057645f, 0.0008400637307204306f, 0.0014188543427735567f, 0.0009591062553226948f, 0.0009442594018764794f, 0.0007811490213498473f, 0.0010294269304722548f, 0.0008788335253484547f, 0.0009235964971594512f, 0.000882078311406076f, 0.0008389255963265896f, 0.0005515899392776191f, 0.0006237131310626864f, 0.0021812112536281347f, 0.0013686232268810272f, 0.0005886069848202169f, 0.0010618730448186398f, 0.0013049235567450523f, 0.0006790419574826956f, 0.000981781049631536f, 0.000929621746763587f, 0.0023998424876481295f, 0.001327277859672904f, 0.0005928209284320474f, 0.0002487506135366857f, 0.0022229005116969347f, 0.000932462455239147f, 0.0008809224236756563f, 0.0006655767792835832f, 0.001091970014385879f, 0.0009607380488887429f, 0.001216996693983674f, 0.0006348143215291202f, 0.0008264487260021269f, 0.0016734714154154062f, 0.0013318898854777217f, 0.002046590205281973f, 0.0007392597617581487f, 0.0014285037759691477f, 0.0007520101498812437f, 0.000619404308963567f, 0.000766792509239167f, 0.0009121183538809419f, 0.0006117583834566176f, 0.0006874442915432155f, 0.0009722285903990269f, 0.0009568296954967082f, 0.001505185617133975f, 0.0010838969610631466f, 0.000959095370490104f, 0.0013045277446508408f, 0.0007597613148391247f, 0.0006840758724138141f, 0.000516654399689287f, 0.0010522340890020132f, 0.0011747286189347506f, 0.0008997637196443975f, 0.0003225086838938296f, 0.0015864985762163997f, 0.0010018921457231045f, 0.0017815888859331608f, 0.0010742846643552184f, 0.0005361864459700882f, 0.000887389644049108f, 0.0008640572777949274f, 0.0013105852995067835f, 0.00032537803053855896f, 0.0008301009656861424f, 0.0021283316891640425f, 0.0004786721256095916f, 0.0008974659140221775f, 0.0009084447519853711f, 0.0008981431601569057f, 0.0007708268822170794f, 0.002066753339022398f, 0.0007189474417828023f, 0.0014268760569393635f, 0.0013472492573782802f, 0.0008802983211353421f, 0.000496064021717757f, 0.0007091378793120384f, 0.0005539783742278814f);
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;

static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.013666926883161068f;
static const ai_float _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.025012202560901642f;
static const ai_float _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003261500969529152f, 0.0030052748043090105f, 0.002736638067290187f, 0.004053353797644377f, 0.0035349710378795862f, 0.0037799037527292967f, 0.002943511586636305f, 0.0036994670517742634f, 0.0034156194888055325f, 0.0035571998450905085f, 0.0036417609080672264f, 0.0033400452230125666f, 0.0031394988764077425f, 0.002708402229472995f, 0.003796932054683566f, 0.002284061396494508f, 0.003188556991517544f, 0.0033679918851703405f, 0.0037036470603197813f, 0.0030658075120300055f, 0.002739490708336234f, 0.00261966185644269f, 0.003200366860255599f, 0.004191142972558737f, 0.003721565008163452f, 0.00371505762450397f, 0.0038267429918050766f, 0.003953607752919197f, 0.003939282614737749f, 0.003366069635376334f, 0.0030941732693463564f, 0.0032071773894131184f, 0.00422118604183197f, 0.003586540697142482f, 0.003536426229402423f, 0.002909604460000992f, 0.003940027207136154f, 0.004931549075990915f, 0.0038091042079031467f, 0.003120486158877611f, 0.003318209433928132f, 0.0025961913634091616f, 0.0036760857328772545f, 0.002766429213806987f, 0.003813057905063033f, 0.003109418321400881f, 0.003565167309716344f, 0.003428814234212041f, 0.003139319596812129f, 0.0031765822786837816f, 0.0029063597321510315f, 0.002858224557712674f, 0.0028134402818977833f, 0.003537943586707115f, 0.0028619489166885614f, 0.00331948883831501f, 0.004289886448532343f, 0.0037952479906380177f, 0.00283321482129395f, 0.0030304049141705036f, 0.0029889510478824377f, 0.0029379071202129126f, 0.0029091155156493187f, 0.0038451238069683313f, 0.0032771939877420664f, 0.003351096762344241f, 0.00391447264701128f, 0.003522442653775215f, 0.004719598684459925f, 0.0033549442887306213f, 0.0028316215611994267f, 0.003340761177241802f, 0.0036895854864269495f, 0.0029666265472769737f, 0.0035021761432290077f, 0.003514065407216549f, 0.002782398834824562f, 0.004535817075520754f, 0.0037356000393629074f, 0.0028789800126105547f, 0.0028080742340534925f, 0.002778146881610155f, 0.003077083732932806f, 0.0036796415224671364f, 0.004123908467590809f, 0.00319842342287302f, 0.003396145300939679f, 0.002784695941954851f, 0.0036102132871747017f, 0.00409884937107563f, 0.00270965788513422f, 0.0026025506667792797f, 0.0033970074728131294f, 0.002578910905867815f, 0.0031830626539885998f, 0.0041615767404437065f, 0.003055157605558634f, 0.0033989264629781246f, 0.0038553376216441393f, 0.003443716326728463f, 0.003839301411062479f, 0.0034231271129101515f, 0.0040278201922774315f, 0.0034629476722329855f, 0.0032257703132927418f, 0.003421732457354665f, 0.0027802130207419395f, 0.003943971823900938f, 0.004799044691026211f, 0.004126966930925846f, 0.0030794613994657993f, 0.0029906972777098417f, 0.0031093622092157602f, 0.0036989846266806126f, 0.0034929162357002497f, 0.003288357285782695f, 0.003078752662986517f, 0.004125604405999184f, 0.002569700824096799f, 0.002445441437885165f, 0.0033001177944242954f, 0.003189781215041876f, 0.004801387432962656f, 0.003171248361468315f, 0.004339603707194328f, 0.0035858801566064358f, 0.0027685794048011303f, 0.004077417775988579f);
static const ai_layer_format_type _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.024843953549861908f;
static const ai_float _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.10442519187927246f;
static const ai_float _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0038283569738268852f, 0.0034303278662264347f, 0.003931506536900997f, 0.0031583732925355434f, 0.0028623833786696196f, 0.0038109763991087675f, 0.002977008931338787f, 0.0030225266236811876f, 0.00556427426636219f, 0.003330419072881341f, 0.0035197187680751085f, 0.0033130187075585127f, 0.0033536176197230816f, 0.003186475485563278f, 0.003382072551175952f, 0.00269129266962409f, 0.002765403827652335f, 0.0038513129111379385f, 0.002913203090429306f, 0.004431582055985928f, 0.004340956453233957f, 0.0028629370499402285f, 0.0038981386460363865f, 0.003845283528789878f, 0.004196683410555124f, 0.002577753970399499f, 0.0035610590130090714f, 0.0036030530463904142f, 0.002167214872315526f, 0.0039898427203297615f, 0.0031911812257021666f, 0.0041535282507538795f, 0.004222718067467213f, 0.0038245117757469416f, 0.0026827454566955566f, 0.0027887492906302214f, 0.0043499404564499855f, 0.0030824539717286825f, 0.004000284243375063f, 0.0032455602195113897f, 0.00461656553670764f, 0.004193924367427826f, 0.003662017174065113f, 0.0026366007514297962f, 0.003205097746104002f, 0.00282282498665154f, 0.002887740032747388f, 0.0032200973946601152f, 0.0026725793723016977f, 0.0037756336387246847f, 0.003659216919913888f, 0.003625529585406184f, 0.0029137141536921263f, 0.003224041312932968f, 0.004079059697687626f, 0.003483464242890477f, 0.0036918013356626034f, 0.0035545260179787874f, 0.003457453567534685f, 0.0045478162355721f, 0.00429218215867877f, 0.0030759789515286684f, 0.0025328274350613356f, 0.0033393881749361753f, 0.0030933001544326544f, 0.0026902956888079643f, 0.00349790439940989f, 0.0028799553401768208f, 0.005671716295182705f, 0.0031887395307421684f, 0.0033571317326277494f, 0.0028541290666908026f, 0.003918044734746218f, 0.0032463541720062494f, 0.0032520380336791277f, 0.0033828055020421743f, 0.003140986431390047f, 0.0028693301137536764f, 0.003622869262471795f, 0.002591595286503434f, 0.003908130805939436f, 0.0028791800141334534f, 0.003996147308498621f, 0.003244532737880945f, 0.0035693852696567774f, 0.0037564632948487997f, 0.003754796227440238f, 0.002570855664089322f, 0.0038297143764793873f, 0.0034130073618143797f, 0.0030651811975985765f, 0.0022299024276435375f, 0.0029653406236320734f, 0.003959283698350191f, 0.003785473294556141f, 0.0034975442104041576f, 0.0025444584898650646f, 0.004085470922291279f, 0.003364146687090397f, 0.002927162451669574f, 0.0034107211977243423f, 0.0038893548771739006f, 0.0028940036427229643f, 0.004209103528410196f, 0.003570378292351961f, 0.002881949068978429f, 0.002642995910719037f, 0.002978513017296791f, 0.002736096503213048f, 0.003293746616691351f, 0.003977205138653517f, 0.003540770150721073f, 0.003428694559261203f, 0.003372863167896867f, 0.004100387450307608f, 0.002430780790746212f, 0.0030280037317425013f, 0.0039905677549541f, 0.0038700548466295004f, 0.003934893291443586f, 0.0032029645517468452f, 0.0030531154479831457f, 0.003067656885832548f, 0.004040361847728491f, 0.004427590407431126f, 0.004280532710254192f, 0.0027976466808468103f, 0.004359477665275335f, 0.003352157771587372f, 0.004073229152709246f, 0.0037092340644448996f, 0.0037186858244240284f, 0.0030646224040538073f, 0.00440954091027379f, 0.003060269635170698f, 0.004048237111419439f, 0.004214882850646973f, 0.004264754243195057f, 0.004166904836893082f, 0.004317749757319689f, 0.002887316048145294f, 0.003347972175106406f, 0.002871707547456026f, 0.0025630902964621782f, 0.003456768346950412f, 0.003680853173136711f, 0.004276429768651724f, 0.00381733407266438f, 0.004664178937673569f, 0.0038673572707921267f, 0.004296479746699333f, 0.0027307316195219755f, 0.00348992389626801f, 0.004109671339392662f, 0.005008275620639324f, 0.0036536918487399817f, 0.0029692091047763824f, 0.002864655340090394f, 0.002751483116298914f, 0.004705351777374744f, 0.0025646956637501717f, 0.003804256906732917f, 0.002658636774867773f, 0.004664608743041754f, 0.003138085128739476f, 0.002663652179762721f, 0.0030237340833991766f, 0.004322669934481382f, 0.003296792972832918f, 0.004492313601076603f, 0.003446976887062192f, 0.0025863214395940304f, 0.0027486032340675592f, 0.002486045937985182f, 0.0031740956474095583f, 0.0044908407144248486f, 0.0034159384667873383f, 0.0033041026908904314f, 0.003795414697378874f, 0.0030934717506170273f, 0.002055444987490773f, 0.002816889900714159f, 0.0039717648178339005f, 0.004414410330355167f, 0.003812300506979227f, 0.0035172614734619856f, 0.003491884795948863f, 0.0052504814229905605f, 0.004270868841558695f, 0.004241467919200659f, 0.003219946986064315f, 0.003498981473967433f, 0.003122838446870446f, 0.002994536655023694f, 0.0033353574108332396f, 0.004062555730342865f, 0.005823649000376463f, 0.003947885241359472f, 0.004398509860038757f, 0.0030919162090867758f, 0.00394166586920619f, 0.00449044443666935f, 0.003538028569892049f, 0.003299211384728551f, 0.0050963652320206165f, 0.0027675828896462917f, 0.002542247297242284f, 0.0038988494779914618f, 0.004962562117725611f, 0.004064686596393585f, 0.003596272086724639f, 0.003822144353762269f, 0.003392141778022051f, 0.0041517713107168674f, 0.0036729970015585423f, 0.0027388117741793394f, 0.0031391747761517763f, 0.0028597936034202576f, 0.002933953423053026f, 0.00516262324526906f, 0.003127904376015067f, 0.0035144968423992395f, 0.0031807785853743553f, 0.004476275760680437f, 0.0026924756821244955f, 0.00342765380628407f, 0.002639621030539274f, 0.0024801341351121664f, 0.0028314152732491493f, 0.0034369088243693113f, 0.004354249686002731f, 0.0037863189354538918f, 0.0038208202458918095f, 0.0035095929633826017f, 0.004503197502344847f, 0.0031730092596262693f, 0.0036845749709755182f, 0.0045654005371034145f, 0.0034325472079217434f, 0.0034741144627332687f, 0.003897189162671566f, 0.002622763393446803f, 0.0032828906551003456f, 0.005009082145988941f, 0.0039591402746737f, 0.004056219942867756f, 0.0025599640794098377f, 0.003992128185927868f, 0.0025130913127213717f, 0.0023556966334581375f, 0.0033517670817673206f, 0.0025923762004822493f, 0.003243803745135665f, 0.0028262778650969267f, 0.0033654829021543264f, 0.0023775496520102024f);
static const ai_layer_format_type _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724220931529999f;
static const ai_i8 _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 2;
static const ai_u16 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_dilation_H_const_u16 = 2;
static const ai_size _separation_separation_0_separation_0_1_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.011860989034175873f;
static const ai_i8 _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.011860989034175873f;
static const ai_float _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.016214050352573395f;
static const ai_float _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003599371761083603f, 0.003680578665807843f, 0.0032914148177951574f, 0.00377593282610178f, 0.0034743521828204393f, 0.003544763196259737f, 0.003916978370398283f, 0.003700193716213107f, 0.0033946845214813948f, 0.004105557221919298f, 0.003273491747677326f, 0.0030226954258978367f, 0.003099520457908511f, 0.0030072107911109924f, 0.0029864965472370386f, 0.0037210823502391577f, 0.003157916944473982f, 0.0035017465706914663f, 0.004983570426702499f, 0.0039746579714119434f, 0.003660365240648389f, 0.0030198392923921347f, 0.0032360528130084276f, 0.003736706916242838f, 0.00451436685398221f, 0.003599290270358324f, 0.003743360284715891f, 0.005109961610287428f, 0.003963853232562542f, 0.003907809499651194f, 0.0035404483787715435f, 0.004513943567872047f, 0.003348924219608307f, 0.003931145649403334f, 0.0040937731973826885f, 0.0032623079605400562f, 0.003988912329077721f, 0.004592193756252527f, 0.003171310992911458f, 0.003337924601510167f, 0.002838518237695098f, 0.0032805106602609158f, 0.0034938484895974398f, 0.0034330300986766815f, 0.0036797767970710993f, 0.003218118567019701f, 0.003588326508179307f, 0.003988614305853844f, 0.0030713938176631927f, 0.00360684422776103f, 0.003587746061384678f, 0.003643941367045045f, 0.0032159185502678156f, 0.003885082434862852f, 0.0026365991216152906f, 0.003718266263604164f, 0.004951611161231995f, 0.0031318538822233677f, 0.0028146144468337297f, 0.0037677853833884f, 0.003416758496314287f, 0.0032308020163327456f, 0.003790247021242976f, 0.0034811210352927446f, 0.0036791344173252583f, 0.0032256939448416233f, 0.0035175341181457043f, 0.004543894901871681f, 0.003506703535094857f, 0.004397780168801546f, 0.0036066314205527306f, 0.004345322493463755f, 0.0035251369699835777f, 0.0031030247919261456f, 0.003341097617521882f, 0.004211709834635258f, 0.002798889996483922f, 0.004445784259587526f, 0.003559786593541503f, 0.004006061237305403f, 0.003514413256198168f, 0.0032712088432163f, 0.0038323302287608385f, 0.003095088293775916f, 0.0050145783461630344f, 0.0032091683242470026f, 0.004281975328922272f, 0.0041322712786495686f, 0.003913929220288992f, 0.003119568806141615f, 0.004507976118475199f, 0.004288609139621258f, 0.0031792987138032913f, 0.003600992960855365f, 0.004097608383744955f, 0.003823945764452219f, 0.003916491754353046f, 0.003030412597581744f, 0.0036847619339823723f, 0.0034781016875058413f, 0.0035400802735239267f, 0.0037530132103711367f, 0.004572931211441755f, 0.004024572670459747f, 0.003324316581711173f, 0.003594563575461507f, 0.003325908910483122f, 0.0038840302731841803f, 0.004073942545801401f, 0.0033762925304472446f, 0.003662951523438096f, 0.003336341120302677f, 0.0032729979138821363f, 0.0037875750567764044f, 0.00411546416580677f, 0.003463002387434244f, 0.0035722535103559494f, 0.003532325616106391f, 0.0029222387820482254f, 0.002889865543693304f, 0.0033517705742269754f, 0.004296661354601383f, 0.0036079278215765953f, 0.004349274095147848f, 0.0025775516405701637f, 0.004689532797783613f, 0.003872442524880171f, 0.005040000658482313f);
static const ai_layer_format_type _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.026907363906502724f;
static const ai_float _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.08027271926403046f;
static const ai_float _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003046180121600628f, 0.002704867161810398f, 0.003531852038577199f, 0.004117421340197325f, 0.003419244894757867f, 0.0034000840969383717f, 0.0033911308273673058f, 0.00283201620914042f, 0.004179248120635748f, 0.0041161454282701015f, 0.0029273831751197577f, 0.003478436730802059f, 0.0037495519500225782f, 0.00318312575109303f, 0.0031347020994871855f, 0.004462546203285456f, 0.0033228404354304075f, 0.002637262921780348f, 0.0032001954969018698f, 0.0028996355831623077f, 0.003869549371302128f, 0.003428548574447632f, 0.003496676217764616f, 0.003175250254571438f, 0.0032398183830082417f, 0.002476510824635625f, 0.003212651237845421f, 0.0029835712630301714f, 0.002961218124255538f, 0.003414591308683157f, 0.0036787865683436394f, 0.003241622820496559f, 0.00371972331777215f, 0.0030304582323879004f, 0.003740061307325959f, 0.0042763627134263515f, 0.0035092500038444996f, 0.003822167171165347f, 0.003012936096638441f, 0.003459806554019451f, 0.003484673798084259f, 0.0034671262837946415f, 0.002532548038288951f, 0.002864446258172393f, 0.0026872102171182632f, 0.003333678003400564f, 0.0038506770506501198f, 0.0038513040635734797f, 0.003346651326864958f, 0.003774630604311824f, 0.004054385703057051f, 0.0031840410083532333f, 0.0024077496491372585f, 0.0036842585541307926f, 0.002933894284069538f, 0.0029220229480415583f, 0.003088643541559577f, 0.004555435385555029f, 0.002755926689133048f, 0.004426277242600918f, 0.0033239976037293673f, 0.0036265712697058916f, 0.0036117653362452984f, 0.003699276130646467f, 0.0033918600529432297f, 0.0034822053276002407f, 0.003010821295902133f, 0.003438312327489257f, 0.003137393156066537f, 0.0037827682681381702f, 0.003131172386929393f, 0.003147844457998872f, 0.0036826953291893005f, 0.00321266264654696f, 0.00297576654702425f, 0.00349681219086051f, 0.004389953799545765f, 0.003344917204231024f, 0.003133445978164673f, 0.0042393808253109455f, 0.003552019828930497f, 0.0029548495076596737f, 0.0033881482668220997f, 0.0036716784816235304f, 0.004490560851991177f, 0.0032648181077092886f, 0.003323750337585807f, 0.003430282697081566f, 0.0031911679543554783f, 0.00327130313962698f, 0.003204213920980692f, 0.0026595902163535357f, 0.0029487849678844213f, 0.002744266763329506f, 0.0028590839356184006f, 0.0032483807299286127f, 0.0039709522388875484f, 0.0035803094506263733f, 0.0032659731805324554f, 0.0034323930740356445f, 0.004042094573378563f, 0.0030288645066320896f, 0.0033025050070136786f, 0.0034688706509768963f, 0.0034191333688795567f, 0.0025378158316016197f, 0.0034184588585048914f, 0.0028234480414539576f, 0.0030067889019846916f, 0.0033265668898820877f, 0.0038950347807258368f, 0.0038167634047567844f, 0.003349297447130084f, 0.004635707475244999f, 0.004245139192789793f, 0.003360781352967024f, 0.002490587532520294f, 0.0024892869405448437f, 0.003161140950396657f, 0.00279333908110857f, 0.0029891778249293566f, 0.0053955791518092155f, 0.004012772813439369f, 0.0037057979498058558f, 0.002804567338898778f, 0.0034870507661253214f, 0.003852950409054756f, 0.00382507243193686f, 0.003898419439792633f, 0.0032832687720656395f, 0.0035882615484297276f, 0.003541497280821204f, 0.00496223708614707f, 0.003052127780392766f, 0.003340203082188964f, 0.0033543137833476067f, 0.003338153939694166f, 0.0040609813295304775f, 0.003178226761519909f, 0.003179633291438222f, 0.0032579225953668356f, 0.0026044410187751055f, 0.0031950173433870077f, 0.002451557433232665f, 0.003684412455186248f, 0.0039990609511733055f, 0.0037846954073756933f, 0.004117659758776426f, 0.0029521319083869457f, 0.00307573308236897f, 0.0030914382077753544f, 0.004985323175787926f, 0.0029867871198803186f, 0.003185098525136709f, 0.002955133793875575f, 0.0030131686944514513f, 0.005200068932026625f, 0.0028151459991931915f, 0.003580661490559578f, 0.0030873892828822136f, 0.0034998992923647165f, 0.004286548588424921f, 0.004027226008474827f, 0.004364703316241503f, 0.004472542088478804f, 0.0037916540168225765f, 0.0031415175180882215f, 0.003580044023692608f, 0.00399330398067832f, 0.0036278392653912306f, 0.003898408729583025f, 0.003540107747539878f, 0.002826868323609233f, 0.003055520122870803f, 0.0051331366412341595f, 0.0030946671031415462f, 0.004066711291670799f, 0.0027112294919788837f, 0.002982133300974965f, 0.003393622115254402f, 0.0028061792254447937f, 0.0030021769925951958f, 0.003299900097772479f, 0.004219340160489082f, 0.0025803304743021727f, 0.0030125894118100405f, 0.003413590369746089f, 0.0030010160990059376f, 0.0036563153844326735f, 0.0034859650768339634f, 0.003947962075471878f, 0.0028730868361890316f, 0.0030768318101763725f, 0.004158492665737867f, 0.0033161970786750317f, 0.0029099774546921253f, 0.003361762734130025f, 0.0031078585889190435f, 0.003791647730395198f, 0.003824177896603942f, 0.004335773177444935f, 0.0031232303008437157f, 0.0028387256897985935f, 0.0032471180893480778f, 0.0035007924307137728f, 0.0027540097944438457f, 0.003177656326442957f, 0.0034060897305607796f, 0.003135743783786893f, 0.0037678200751543045f, 0.004276892635971308f, 0.003017885610461235f, 0.0034242274705320597f, 0.003225629450753331f, 0.00434475252404809f, 0.003610860090702772f, 0.0036409355234354734f, 0.002995460294187069f, 0.0034115517046302557f, 0.0027824596036225557f, 0.003735960926860571f, 0.002985960803925991f, 0.0037015776615589857f, 0.003053064225241542f, 0.0036315240431576967f, 0.00315888412296772f, 0.004047826863825321f, 0.0031098483595997095f, 0.00420530466362834f, 0.0031528067775070667f, 0.003675406565889716f, 0.003737913677468896f, 0.0036397739313542843f, 0.0032061783131211996f, 0.0033207819797098637f, 0.003474745200946927f, 0.003932371269911528f, 0.003369150683283806f, 0.0028656513895839453f, 0.0031211820896714926f, 0.002532737562432885f, 0.0027022184804081917f, 0.0028354451060295105f, 0.0033386610448360443f, 0.00436004251241684f, 0.0027947931084781885f, 0.0031029749661684036f, 0.003377593122422695f, 0.003181252395734191f, 0.003462231485173106f, 0.002678909106180072f, 0.0033842683769762516f, 0.004021767061203718f, 0.0037248432636260986f, 0.0032796126324683428f, 0.003282439662143588f);
static const ai_layer_format_type _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04718940332531929f;
static const ai_i8 _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 4;
static const ai_u16 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_dilation_H_const_u16 = 4;
static const ai_size _separation_separation_0_separation_0_2_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.010853398591279984f;
static const ai_i8 _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.010853398591279984f;
static const ai_float _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.020277325063943863f;
static const ai_float _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003981803078204393f, 0.0038352212868630886f, 0.004109362605959177f, 0.004970685578882694f, 0.0033452024217694998f, 0.003646165132522583f, 0.00413853395730257f, 0.003124476410448551f, 0.0029650807846337557f, 0.002924290718510747f, 0.003397067543119192f, 0.0037138997577130795f, 0.0028121592476963997f, 0.003542159916833043f, 0.0042024957947432995f, 0.0033186255022883415f, 0.0037727737799286842f, 0.0035962238907814026f, 0.00299992342479527f, 0.003421521047130227f, 0.004161580465734005f, 0.003296018112450838f, 0.0034211240708827972f, 0.004058514256030321f, 0.003821697784587741f, 0.003693152219057083f, 0.004096966236829758f, 0.003284742822870612f, 0.0034592419397085905f, 0.004319092258810997f, 0.003463944187387824f, 0.0042660897597670555f, 0.0038615139201283455f, 0.004143106751143932f, 0.0034566568210721016f, 0.003541837213560939f, 0.0029586711898446083f, 0.00370206986553967f, 0.004031370393931866f, 0.004001104272902012f, 0.003272305941209197f, 0.0038783117197453976f, 0.003641009097918868f, 0.0033745006658136845f, 0.004245030228048563f, 0.003956452943384647f, 0.005494214128702879f, 0.003779532853513956f, 0.004751850850880146f, 0.0032675100956112146f, 0.003531029215082526f, 0.0031105801463127136f, 0.005288935732096434f, 0.002819094341248274f, 0.0036369487643241882f, 0.003364286385476589f, 0.004175042267888784f, 0.0029836378525942564f, 0.0036944877356290817f, 0.003821774385869503f, 0.0035525308921933174f, 0.0037641245871782303f, 0.004055242519825697f, 0.0036439409013837576f, 0.003889762796461582f, 0.0040439036674797535f, 0.004281018394976854f, 0.004843182396143675f, 0.0034145498648285866f, 0.0035439657513052225f, 0.0030211685225367546f, 0.0033909818157553673f, 0.0034700206015259027f, 0.003761993022635579f, 0.004826044663786888f, 0.003341610776260495f, 0.0026594989467412233f, 0.003577391617000103f, 0.0034993046429008245f, 0.003756848629564047f, 0.003745099762454629f, 0.0038520130328834057f, 0.003109773388132453f, 0.0049432022497057915f, 0.003607327351346612f, 0.003762288251891732f, 0.0038952825125306845f, 0.003356225322932005f, 0.003937307745218277f, 0.0031564519740641117f, 0.003734468249604106f, 0.003551722504198551f, 0.003644634736701846f, 0.0035057628992944956f, 0.0032313517294824123f, 0.004264724440872669f, 0.003594787325710058f, 0.004354770760983229f, 0.0032585752196609974f, 0.0038188942708075047f, 0.0034377507399767637f, 0.003465765854343772f, 0.00414902251213789f, 0.003857930889353156f, 0.005229484289884567f, 0.0037922451738268137f, 0.003412920283153653f, 0.0033760168589651585f, 0.0035378255415707827f, 0.0044889007695019245f, 0.0035054415930062532f, 0.003435315564274788f, 0.0035811229608953f, 0.0041765677742660046f, 0.004179530777037144f, 0.0033131632953882217f, 0.003357916371896863f, 0.0033373369369655848f, 0.004143137950450182f, 0.0037511931732296944f, 0.003428433323279023f, 0.003949651028960943f, 0.004106911364942789f, 0.004870282951742411f, 0.003543489845469594f, 0.0033609243109822273f, 0.004132431466132402f, 0.00383538450114429f);
static const ai_layer_format_type _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.031286198645830154f;
static const ai_float _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.09588755667209625f;
static const ai_float _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.002877413062378764f, 0.0038070629816502333f, 0.003296952461823821f, 0.0045282854698598385f, 0.0034757275134325027f, 0.003568238578736782f, 0.00358830438926816f, 0.003084963420405984f, 0.0028694779612123966f, 0.0028748370241373777f, 0.0043798587284982204f, 0.0029238606803119183f, 0.0029319310560822487f, 0.0037275124341249466f, 0.003246221924200654f, 0.0031085072550922632f, 0.0034274582285434008f, 0.003669856349006295f, 0.0034663076512515545f, 0.0037794881500303745f, 0.0038996748626232147f, 0.0037639860529452562f, 0.003908465150743723f, 0.0031314927618950605f, 0.0030380107928067446f, 0.0033100778236985207f, 0.0033177556470036507f, 0.0029036891646683216f, 0.0034534300211817026f, 0.0030600132886320353f, 0.0029585363809019327f, 0.0031455557327717543f, 0.0032953701447695494f, 0.003865147242322564f, 0.00328557169996202f, 0.0031605863478034735f, 0.0030657025054097176f, 0.0034330240450799465f, 0.003845046041533351f, 0.0036819716915488243f, 0.0037506672088056803f, 0.0029183337464928627f, 0.0030773021280765533f, 0.0034537799656391144f, 0.004497555550187826f, 0.0028390767984092236f, 0.0039013689383864403f, 0.0032352572306990623f, 0.002892783610150218f, 0.0028002788312733173f, 0.002944567706435919f, 0.0032002890948206186f, 0.0030095349065959454f, 0.002619223902001977f, 0.003396042622625828f, 0.003323537530377507f, 0.002689347369596362f, 0.0029201193246990442f, 0.002798945177346468f, 0.004193653352558613f, 0.0037509133107960224f, 0.002974411938339472f, 0.004168254788964987f, 0.0030906093306839466f, 0.0030205671209841967f, 0.003056562040001154f, 0.0034400189761072397f, 0.002574766054749489f, 0.0032135185319930315f, 0.002915057120844722f, 0.0030659614130854607f, 0.0027898591943085194f, 0.0033362405374646187f, 0.0038757920265197754f, 0.0027991763781756163f, 0.0029548986349254847f, 0.003076984779909253f, 0.0034235133789479733f, 0.0030077467672526836f, 0.0028761753346771f, 0.0028660795651376247f, 0.0028623631224036217f, 0.0030478995759040117f, 0.0038347875233739614f, 0.0029038703069090843f, 0.0031535769812762737f, 0.003166611772030592f, 0.0025818906724452972f, 0.0032589146867394447f, 0.003168505383655429f, 0.0032752270344644785f, 0.0025852378457784653f, 0.002562180859968066f, 0.003226491389796138f, 0.003014778019860387f, 0.0025466301012784243f, 0.0027584685012698174f, 0.0028755958192050457f, 0.003196431789547205f, 0.003961749840527773f, 0.004129569511860609f, 0.00397935276851058f, 0.0032893726602196693f, 0.0034865292254835367f, 0.0038380303885787725f, 0.0032777211163192987f, 0.003967208322137594f, 0.003533901646733284f, 0.002719324082136154f, 0.002495931927114725f, 0.0031998062040656805f, 0.004121649544686079f, 0.0036979694850742817f, 0.0028131359722465277f, 0.004489879589527845f, 0.0030147996731102467f, 0.004370450042188168f, 0.0035059016663581133f, 0.0023669907823204994f, 0.0038824540097266436f, 0.003250518348067999f, 0.0036819903180003166f, 0.003602877724915743f, 0.0035016664769500494f, 0.0038814740255475044f, 0.003465121379122138f, 0.002941118087619543f, 0.0035542137920856476f, 0.003643022384494543f, 0.003030289663001895f, 0.003135388484224677f, 0.00347530678845942f, 0.003308303188532591f, 0.0031010168604552746f, 0.0038237383123487234f, 0.002859198022633791f, 0.0035150893963873386f, 0.003107270458713174f, 0.0034507750533521175f, 0.003752014832571149f, 0.0031657135114073753f, 0.0032826352398842573f, 0.0039257388561964035f, 0.0031821599695831537f, 0.002905366476625204f, 0.0031872056424617767f, 0.004288588184863329f, 0.0035566643346101046f, 0.003042239462956786f, 0.0034224437549710274f, 0.0031040709000080824f, 0.004001535475254059f, 0.0029594937805086374f, 0.0032481879461556673f, 0.00374146387912333f, 0.0031620883382856846f, 0.0033176240976899862f, 0.0037350545171648264f, 0.0033219412434846163f, 0.003830419387668371f, 0.0027971938252449036f, 0.00322209345176816f, 0.003321689320728183f, 0.003388786455616355f, 0.0031809762585908175f, 0.003658517962321639f, 0.003947208635509014f, 0.00449367705732584f, 0.0028403846081346273f, 0.0030814986675977707f, 0.0038786851800978184f, 0.0028696106746792793f, 0.004686100874096155f, 0.0032635864336043596f, 0.003458535997197032f, 0.003988577052950859f, 0.0030609751120209694f, 0.0030881804414093494f, 0.0025556625332683325f, 0.004290522076189518f, 0.0028642122633755207f, 0.003754810895770788f, 0.003444039262831211f, 0.0032821078784763813f, 0.0034953728318214417f, 0.003398386761546135f, 0.0032770673278719187f, 0.0041116331703960896f, 0.0031063256319612265f, 0.003647376550361514f, 0.004035276360809803f, 0.004345257300883532f, 0.0031792724039405584f, 0.0034808251075446606f, 0.0029873554594814777f, 0.0030743919778615236f, 0.004375201649963856f, 0.0036446077283471823f, 0.0038302557077258825f, 0.0035893672611564398f, 0.0037205861881375313f, 0.00363182183355093f, 0.003459448693320155f, 0.0027993498370051384f, 0.003169773845002055f, 0.00311233545653522f, 0.0026467000134289265f, 0.0035467634443193674f, 0.0037588770501315594f, 0.004157245624810457f, 0.003084452822804451f, 0.003748183837160468f, 0.003247025655582547f, 0.003947616089135408f, 0.003538493998348713f, 0.0029531663749367f, 0.003217916702851653f, 0.0031137648038566113f, 0.003960121423006058f, 0.003340443130582571f, 0.0037983497604727745f, 0.0033021762501448393f, 0.0033853882923722267f, 0.003922301810234785f, 0.003199887229129672f, 0.003061031922698021f, 0.0030725058168172836f, 0.003365275915712118f, 0.0027355970814824104f, 0.002673921873793006f, 0.002586506772786379f, 0.0035968238953500986f, 0.0036617813166230917f, 0.00339081441052258f, 0.0030578880105167627f, 0.00417670700699091f, 0.0037515144795179367f, 0.0030124043114483356f, 0.0037689961027354f, 0.003749747294932604f, 0.003474873723462224f, 0.004769415594637394f, 0.0025202168617397547f, 0.003280811244621873f, 0.003275819355621934f, 0.0033821118995547295f, 0.0028610299341380596f, 0.002823049435392022f, 0.004074098076671362f, 0.0032484971452504396f, 0.003619828727096319f, 0.003261357545852661f, 0.003573377151042223f, 0.0031618124339729548f, 0.004253591410815716f, 0.002969165565446019f);
static const ai_layer_format_type _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04719915613532066f;
static const ai_i8 _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 8;
static const ai_u16 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_dilation_H_const_u16 = 8;
static const ai_size _separation_separation_0_separation_0_3_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.0160419549793005f;
static const ai_i8 _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.0160419549793005f;
static const ai_float _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.022363755851984024f;
static const ai_float _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0036580075975507498f, 0.0042332373559474945f, 0.004277915693819523f, 0.0047053019516170025f, 0.003364302683621645f, 0.0039826505817472935f, 0.003862950252369046f, 0.003931739833205938f, 0.0033061052672564983f, 0.003970847465097904f, 0.0034281862899661064f, 0.003073423868045211f, 0.004155715927481651f, 0.0034177182242274284f, 0.003912590444087982f, 0.0034850495867431164f, 0.003640698501840234f, 0.004756289999932051f, 0.003445451380684972f, 0.0035979137755930424f, 0.00400862330570817f, 0.0034561455249786377f, 0.004813713487237692f, 0.0042421286925673485f, 0.004131309222429991f, 0.0038044399116188288f, 0.004681088961660862f, 0.004672981798648834f, 0.003224077867344022f, 0.0034672014880925417f, 0.0038532614707946777f, 0.003465267363935709f, 0.0041933003813028336f, 0.003619811963289976f, 0.004392408765852451f, 0.004081973806023598f, 0.004282759036868811f, 0.003151561599224806f, 0.003599558025598526f, 0.004261492285877466f, 0.004625332076102495f, 0.003551663365215063f, 0.0031014583073556423f, 0.0033963494934141636f, 0.003966712858527899f, 0.003619576571509242f, 0.003592048306018114f, 0.004138911608606577f, 0.004811692051589489f, 0.003662128234282136f, 0.003959718160331249f, 0.0037703586276620626f, 0.00395206967368722f, 0.003974274732172489f, 0.00353332725353539f, 0.0035875868052244186f, 0.003869459731504321f, 0.0037535729352384806f, 0.004287542309612036f, 0.004441276658326387f, 0.004456225782632828f, 0.003276584669947624f, 0.0035938138607889414f, 0.0033825852442532778f, 0.0038133286871016026f, 0.0032870422583073378f, 0.003878498449921608f, 0.004183017648756504f, 0.0037540756165981293f, 0.004185843747109175f, 0.00449011055752635f, 0.003364726435393095f, 0.0035923935938626528f, 0.00453625014051795f, 0.004124886356294155f, 0.0038998043164610863f, 0.0035971980541944504f, 0.0041127074509859085f, 0.004362691193819046f, 0.0038710806984454393f, 0.004147279541939497f, 0.0038282342720776796f, 0.004527293145656586f, 0.0035412106662988663f, 0.003288865555077791f, 0.004551158286631107f, 0.003697828622534871f, 0.0034764683805406094f, 0.002987486310303211f, 0.003851821646094322f, 0.004701070487499237f, 0.004691761452704668f, 0.00385572318919003f, 0.0037336652167141438f, 0.0032778040040284395f, 0.004493167623877525f, 0.0038946745917201042f, 0.0045205820351839066f, 0.004585488233715296f, 0.003837642492726445f, 0.004956954158842564f, 0.004612258169800043f, 0.0033492264337837696f, 0.004707824904471636f, 0.0033054694067686796f, 0.0034213103353977203f, 0.004051845986396074f, 0.004154825117439032f, 0.0033302295487374067f, 0.0031506321392953396f, 0.0034118376206606627f, 0.0042394353076815605f, 0.0049195964820683f, 0.0042140246368944645f, 0.003819500794634223f, 0.0037822306621819735f, 0.004808385390788317f, 0.0033250399865210056f, 0.003709859447553754f, 0.005481827072799206f, 0.0032847104594111443f, 0.004039603751152754f, 0.0037824518512934446f, 0.0031053731217980385f, 0.0028071629349142313f, 0.0034999228082597256f, 0.0037562474608421326f, 0.00411949772387743f);
static const ai_layer_format_type _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.039172105491161346f;
static const ai_float _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.15837179124355316f;
static const ai_float _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003303482197225094f, 0.0030615010764449835f, 0.0037242136895656586f, 0.003740771906450391f, 0.004808658733963966f, 0.003499464364722371f, 0.00354916974902153f, 0.0034875506535172462f, 0.0033670600969344378f, 0.00342768058180809f, 0.0029584881849586964f, 0.004022667650133371f, 0.003424414899200201f, 0.0035203667357563972f, 0.003242287551984191f, 0.004051214084029198f, 0.0035976495128124952f, 0.004034768790006638f, 0.0033298402559012175f, 0.00341118685901165f, 0.0028574573807418346f, 0.0037215803749859333f, 0.0035222272854298353f, 0.004688948858529329f, 0.0035254426766186953f, 0.0029281931929290295f, 0.003504784544929862f, 0.0034714643843472004f, 0.003634505905210972f, 0.003928916994482279f, 0.0030890486668795347f, 0.0033069138880819082f, 0.00290591805242002f, 0.003528654109686613f, 0.0037974799051880836f, 0.003560165408998728f, 0.002901374362409115f, 0.003563708160072565f, 0.003602571552619338f, 0.0031052320264279842f, 0.00342129566706717f, 0.0037797533441334963f, 0.003661012277007103f, 0.0040798005647957325f, 0.0039239805191755295f, 0.003319817828014493f, 0.0030897033866494894f, 0.0030810353346168995f, 0.0030539825093001127f, 0.003652746556326747f, 0.003365050535649061f, 0.002821515314280987f, 0.004286761395633221f, 0.0035687873605638742f, 0.0030040908604860306f, 0.003103358671069145f, 0.003020666539669037f, 0.0033595601562410593f, 0.003758529666811228f, 0.0038421358913183212f, 0.0030849906615912914f, 0.003745132824406028f, 0.003616930218413472f, 0.003348405472934246f, 0.003252994967624545f, 0.0038055647164583206f, 0.0031342303846031427f, 0.0037815638352185488f, 0.004162140190601349f, 0.003425206756219268f, 0.0034312568604946136f, 0.004089687950909138f, 0.0033514504320919514f, 0.0029659292194992304f, 0.0036411385517567396f, 0.0033948251511901617f, 0.0037293857894837856f, 0.0037061728071421385f, 0.0039859130047261715f, 0.0026786550879478455f, 0.0030242616776376963f, 0.003182531800121069f, 0.003422574372962117f, 0.0038326005451381207f, 0.0032805355731397867f, 0.002824042923748493f, 0.0034399600699543953f, 0.004723148420453072f, 0.003542492398992181f, 0.0029481651727110147f, 0.0036396782379597425f, 0.003328826744109392f, 0.0036261228378862143f, 0.0036305065732449293f, 0.004333989229053259f, 0.0026631804648786783f, 0.0032531663309782743f, 0.0031257893424481153f, 0.0032417105976492167f, 0.003713425947353244f, 0.003235024632886052f, 0.00437905453145504f, 0.003848740831017494f, 0.0031494831200689077f, 0.003999532200396061f, 0.0030237161554396152f, 0.0035343023482710123f, 0.0033165679778903723f, 0.003903467208147049f, 0.003375088796019554f, 0.003982648719102144f, 0.0032926525454968214f, 0.0041377670131623745f, 0.0036060980055481195f, 0.00348954601213336f, 0.00410224637016654f, 0.0032552641350775957f, 0.0035756123252213f, 0.003310240339487791f, 0.0030351346358656883f, 0.0034430441446602345f, 0.002850668039172888f, 0.003981136716902256f, 0.0036493658553808928f, 0.003599913325160742f, 0.003696518950164318f, 0.0031352227088063955f, 0.0035646650940179825f, 0.003567276755347848f, 0.004003467038273811f, 0.0031025861389935017f, 0.0036231083795428276f, 0.0033774797338992357f, 0.004211463965475559f, 0.003267195075750351f, 0.0032275365665555f, 0.004651941359043121f, 0.0030122254975140095f, 0.003865441307425499f, 0.0035896841436624527f, 0.0031784388702362776f, 0.002974635222926736f, 0.003970505204051733f, 0.00398286385461688f, 0.003991264384239912f, 0.00364987482316792f, 0.0031656178180128336f, 0.0035755536518990993f, 0.00369906984269619f, 0.003144646994769573f, 0.0034387146588414907f, 0.002600135048851371f, 0.004717017523944378f, 0.003104676026850939f, 0.0038388383109122515f, 0.003957557957619429f, 0.0032346874941140413f, 0.003028459846973419f, 0.003274807706475258f, 0.0031333835795521736f, 0.003292527049779892f, 0.002990261185914278f, 0.003161153057590127f, 0.0030372333712875843f, 0.003850811393931508f, 0.0040028584189713f, 0.004154622089117765f, 0.002587743103504181f, 0.003717494662851095f, 0.003279138822108507f, 0.004025653470307589f, 0.003542765509337187f, 0.0034986238460987806f, 0.003095993772149086f, 0.003202150110155344f, 0.0027659113984555006f, 0.00387337408028543f, 0.003063939046114683f, 0.0026381078641861677f, 0.003918344620615244f, 0.0036182538606226444f, 0.0037180171348154545f, 0.0039477478712797165f, 0.002900922205299139f, 0.003884234232828021f, 0.00347113236784935f, 0.003048933343961835f, 0.003520004916936159f, 0.003814965020865202f, 0.0031778349075466394f, 0.0033522185403853655f, 0.003211621195077896f, 0.003078966401517391f, 0.003172303317114711f, 0.00493481894955039f, 0.003191692288964987f, 0.0034411055967211723f, 0.003496556542813778f, 0.003410245990380645f, 0.0032842643558979034f, 0.003389389021322131f, 0.0049911863170564175f, 0.0028172950260341167f, 0.0035389261320233345f, 0.00320500903762877f, 0.0034070066176354885f, 0.002911203308030963f, 0.0028420565649867058f, 0.0033387166913598776f, 0.003273586742579937f, 0.0032968707382678986f, 0.0032964057754725218f, 0.0037879699375480413f, 0.0033448683097958565f, 0.003703188383951783f, 0.003274511778727174f, 0.004202623851597309f, 0.003581908531486988f, 0.004122023470699787f, 0.004532536491751671f, 0.0034004729241132736f, 0.0039565167389810085f, 0.0031883439514786005f, 0.0035648872144520283f, 0.0041790129616856575f, 0.0029833936132490635f, 0.0034231804311275482f, 0.003013875102624297f, 0.0036154279951006174f, 0.003347088349983096f, 0.0034499927423894405f, 0.002961105667054653f, 0.0035517807118594646f, 0.003831651993095875f, 0.0046633156016469f, 0.003789388108998537f, 0.003246897831559181f, 0.003581474767997861f, 0.0033910362981259823f, 0.004155096132308245f, 0.00406399043276906f, 0.005334538873285055f, 0.003066391684114933f, 0.0037210199516266584f, 0.003778276965022087f, 0.003174395998939872f, 0.0037298856768757105f, 0.00322154862806201f, 0.00346986367367208f, 0.003252187743782997f, 0.003343688091263175f, 0.0041140285320580006f, 0.00433140667155385f, 0.0035083515103906393f, 0.003987880423665047f, 0.003083752701058984f);
static const ai_layer_format_type _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.0472157783806324f;
static const ai_i8 _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 16;
static const ai_u16 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_dilation_H_const_u16 = 16;
static const ai_size _separation_separation_0_separation_0_4_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.01741345413029194f;
static const ai_i8 _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.01741345413029194f;
static const ai_float _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.02313615195453167f;
static const ai_float _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0035026827827095985f, 0.0038553234189748764f, 0.004941578488796949f, 0.0034630843438208103f, 0.003127050818875432f, 0.004057965241372585f, 0.004332535434514284f, 0.003908537793904543f, 0.0033209428656846285f, 0.0034155300818383694f, 0.004201292060315609f, 0.004223207477480173f, 0.00340467831119895f, 0.0034044692292809486f, 0.0037575827445834875f, 0.003119504079222679f, 0.003279781434684992f, 0.003289395710453391f, 0.004037132021039724f, 0.005204271525144577f, 0.002987614367157221f, 0.003737321589142084f, 0.003810759400948882f, 0.005301786586642265f, 0.0037014756817370653f, 0.004327129106968641f, 0.00437933811917901f, 0.004667302127927542f, 0.003856509458273649f, 0.003778936807066202f, 0.0036399317905306816f, 0.00405703391879797f, 0.004288841970264912f, 0.0037066321820020676f, 0.0037549869157373905f, 0.003380914917215705f, 0.0036740547511726618f, 0.0032565495930612087f, 0.004261162597686052f, 0.00426736194640398f, 0.003837128169834614f, 0.0039295325987041f, 0.0036333235912024975f, 0.004292351193726063f, 0.0035149697214365005f, 0.004070361610502005f, 0.003775168675929308f, 0.00341491075232625f, 0.0032510575838387012f, 0.0037078845780342817f, 0.0034271322656422853f, 0.003309662686660886f, 0.004147529136389494f, 0.0033477970864623785f, 0.003762685926631093f, 0.004702686797827482f, 0.0033829729072749615f, 0.0036358495708554983f, 0.0034385717008262873f, 0.0036579095758497715f, 0.0036939869169145823f, 0.0033382901456207037f, 0.0036824767012149096f, 0.0037968256510794163f, 0.003971461206674576f, 0.004336944315582514f, 0.0036491346545517445f, 0.0038521396927535534f, 0.0033237854950129986f, 0.004225797951221466f, 0.003552416805177927f, 0.004644373897463083f, 0.004482013639062643f, 0.003784661181271076f, 0.004479752853512764f, 0.00355497095733881f, 0.003537653014063835f, 0.004924197215586901f, 0.003425407689064741f, 0.0037489342503249645f, 0.004962364677339792f, 0.0032812932040542364f, 0.004482883028686047f, 0.0036502964794635773f, 0.004526951815932989f, 0.004030677489936352f, 0.004624178167432547f, 0.004086893051862717f, 0.0030221990309655666f, 0.003395724343135953f, 0.00351521372795105f, 0.0036356814671307802f, 0.004029680974781513f, 0.004378244746476412f, 0.0036585533525794744f, 0.003444586182013154f, 0.0037632910534739494f, 0.003961618058383465f, 0.004277947824448347f, 0.00395239656791091f, 0.004162441939115524f, 0.0032299424055963755f, 0.004691717214882374f, 0.003646918572485447f, 0.004401073791086674f, 0.003903665579855442f, 0.0036266837269067764f, 0.003395678475499153f, 0.003935568034648895f, 0.004270073492079973f, 0.004003546200692654f, 0.003818891476839781f, 0.003695609513670206f, 0.004818531218916178f, 0.004187747836112976f, 0.0035004608798772097f, 0.0045448108576238155f, 0.0035275700502097607f, 0.0028199960943311453f, 0.0034800455905497074f, 0.004100244492292404f, 0.004345882683992386f, 0.004586482886224985f, 0.004071590956300497f, 0.003179171122610569f, 0.0044260588474571705f, 0.0039306082762777805f, 0.0042914473451673985f);
static const ai_layer_format_type _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.0451962985098362f;
static const ai_float _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.15100158751010895f;
static const ai_float _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0036289566196501255f, 0.004247711505740881f, 0.004283340182155371f, 0.0027332704048603773f, 0.0037451896350830793f, 0.0028778293635696173f, 0.0029757136944681406f, 0.0038142448756843805f, 0.0042364769615232944f, 0.003736130427569151f, 0.0035242943558841944f, 0.004410645458847284f, 0.005880568642169237f, 0.003706211457028985f, 0.0034134825691580772f, 0.0033814290072768927f, 0.003145488677546382f, 0.004165512975305319f, 0.0033200401812791824f, 0.0034018047153949738f, 0.0032165704760700464f, 0.003596274647861719f, 0.003263660706579685f, 0.0033927031327039003f, 0.004330172203481197f, 0.004373639356344938f, 0.003021697513759136f, 0.0036153097171336412f, 0.003251237329095602f, 0.0035128630697727203f, 0.0036138666328042746f, 0.0034172944724559784f, 0.003851323388516903f, 0.003403649665415287f, 0.003031707601621747f, 0.003051633946597576f, 0.0028596590273082256f, 0.0032464242540299892f, 0.003035398432984948f, 0.0028055927250534296f, 0.0033651774283498526f, 0.00315912370570004f, 0.0048457966186106205f, 0.0031479885801672935f, 0.00323934992775321f, 0.003978607710450888f, 0.0030796751379966736f, 0.0034200171940028667f, 0.0044903988018631935f, 0.003203961532562971f, 0.005044548772275448f, 0.003517225617542863f, 0.0035496957134455442f, 0.003402791218832135f, 0.003226330503821373f, 0.0037539966870099306f, 0.003419832792133093f, 0.0031744572333991528f, 0.0033532946836203337f, 0.0032574147917330265f, 0.0034595252946019173f, 0.003960113972425461f, 0.003986371215432882f, 0.003314839443191886f, 0.004364800173789263f, 0.0029512152541428804f, 0.0037942584604024887f, 0.002280543791130185f, 0.0036033729556947947f, 0.003442904679104686f, 0.003436810802668333f, 0.00292676012031734f, 0.004568890668451786f, 0.0034601117949932814f, 0.0032747441437095404f, 0.002993145724758506f, 0.004863271489739418f, 0.005101574119180441f, 0.003061946015805006f, 0.003676068503409624f, 0.0035841655917465687f, 0.0032806650269776583f, 0.0035376555752009153f, 0.002717363415285945f, 0.0040565598756074905f, 0.004473862703889608f, 0.004115668591111898f, 0.003509598784148693f, 0.003320034360513091f, 0.003241409547626972f, 0.003565428080037236f, 0.0031819134019315243f, 0.003972421400249004f, 0.005178309511393309f, 0.0033897364046424627f, 0.0032889810390770435f, 0.003244744148105383f, 0.0038895339239388704f, 0.0040755546651780605f, 0.0030085183680057526f, 0.0038582251872867346f, 0.0036185646895319223f, 0.003206319874152541f, 0.003635163651779294f, 0.002945432672277093f, 0.0038001504726707935f, 0.003792187897488475f, 0.0033846579026430845f, 0.004171222914010286f, 0.004194369539618492f, 0.0027780472300946712f, 0.00313270790502429f, 0.0034638126380741596f, 0.003443333087489009f, 0.002995904767885804f, 0.005419357679784298f, 0.003220659913495183f, 0.003840635297819972f, 0.003856123425066471f, 0.0039027442689985037f, 0.0032600373961031437f, 0.004010113887488842f, 0.0037041965406388044f, 0.0042499941773712635f, 0.0030217436142265797f, 0.0034418830182403326f, 0.0036728880368173122f, 0.003471467876806855f, 0.003131335601210594f, 0.002719772746786475f, 0.003493440104648471f, 0.0035250105429440737f, 0.003686913987621665f, 0.003222706029191613f, 0.003961282782256603f, 0.0037360975984483957f, 0.0030889741610735655f, 0.0038605215959250927f, 0.003683988470584154f, 0.0034756409004330635f, 0.003833578433841467f, 0.003906560596078634f, 0.00363113428466022f, 0.005010618362575769f, 0.0026800716295838356f, 0.0032368807587772608f, 0.0031665826682001352f, 0.0030126217752695084f, 0.0033275459427386522f, 0.0032610674388706684f, 0.0034153438173234463f, 0.0030771843157708645f, 0.002687794156372547f, 0.002727402374148369f, 0.003373002167791128f, 0.003203026484698057f, 0.0031905246432870626f, 0.0035614953376352787f, 0.0038651288487017155f, 0.0032558718230575323f, 0.003727125469595194f, 0.004380684811621904f, 0.003426473354920745f, 0.0033392354380339384f, 0.0034023865591734648f, 0.00528881698846817f, 0.00354908499866724f, 0.003953220788389444f, 0.00318892695941031f, 0.0030350694432854652f, 0.0034137170296162367f, 0.00290707778185606f, 0.003175143152475357f, 0.004943185951560736f, 0.0033570448867976665f, 0.0037756627425551414f, 0.0033366368152201176f, 0.003268423955887556f, 0.0038504854310303926f, 0.003478952683508396f, 0.003412018297240138f, 0.0033606640063226223f, 0.003653881372883916f, 0.0031430029775947332f, 0.0036067247856408358f, 0.002917578676715493f, 0.004018288105726242f, 0.004433050751686096f, 0.004658886697143316f, 0.0035484563559293747f, 0.002933165756985545f, 0.002930255373939872f, 0.00390980439260602f, 0.003689562901854515f, 0.003906168742105365f, 0.003593956120312214f, 0.003190823597833514f, 0.002884901827201247f, 0.0028693233616650105f, 0.0031562962103635073f, 0.003422302659600973f, 0.003074720734730363f, 0.003438137238845229f, 0.0035420216154307127f, 0.004885995294898748f, 0.003680230351164937f, 0.004623685963451862f, 0.0032481185626238585f, 0.003952951170504093f, 0.002933977171778679f, 0.0026736618019640446f, 0.00307058310136199f, 0.0027334140613675117f, 0.0035399929620325565f, 0.003999345935881138f, 0.0032768454402685165f, 0.003532739356160164f, 0.0034375758841633797f, 0.004163284320384264f, 0.0032578681129962206f, 0.00366300530731678f, 0.0030430222395807505f, 0.0028579167556017637f, 0.003241352504119277f, 0.0037947329692542553f, 0.0034168404527008533f, 0.005010900553315878f, 0.004291977733373642f, 0.003885979298502207f, 0.003475008998066187f, 0.003485032357275486f, 0.002990917768329382f, 0.0038028284907341003f, 0.003166911192238331f, 0.00355186453089118f, 0.004422690719366074f, 0.003842008765786886f, 0.003973241429775953f, 0.0025306774768978357f, 0.0026892712339758873f, 0.002854297636076808f, 0.0041729360818862915f, 0.0032950383611023426f, 0.00491612171754241f, 0.0034503922797739506f, 0.0035294650588184595f, 0.003912245389074087f, 0.0036859477404505014f, 0.0030139784794300795f, 0.003248815657570958f, 0.0029770932160317898f, 0.003306032158434391f, 0.003874300280585885f, 0.003471875563263893f, 0.002874438650906086f, 0.004346360918134451f);
static const ai_layer_format_type _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_i8 _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 32;
static const ai_u16 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_dilation_H_const_u16 = 32;
static const ai_size _separation_separation_0_separation_0_5_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.01567385345697403f;
static const ai_i8 _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.01567385345697403f;
static const ai_float _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.021205442026257515f;
static const ai_float _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0043456838466227055f, 0.0035292438697069883f, 0.003880476811900735f, 0.0035100255627185106f, 0.004492482636123896f, 0.0033765018451958895f, 0.0035565821453928947f, 0.00334029458463192f, 0.003593666944652796f, 0.004409340210258961f, 0.004363815300166607f, 0.004531811457127333f, 0.003821930382400751f, 0.004372057039290667f, 0.003630285384133458f, 0.004075098317116499f, 0.0031957130413502455f, 0.004384183324873447f, 0.004083871841430664f, 0.0035689054057002068f, 0.004291771911084652f, 0.004757653921842575f, 0.005223493091762066f, 0.0037227075081318617f, 0.003433831501752138f, 0.003457876155152917f, 0.00539112463593483f, 0.003644317388534546f, 0.003716210601851344f, 0.0033390913158655167f, 0.00405344320461154f, 0.0036591775715351105f, 0.004931154660880566f, 0.004438828676939011f, 0.003776548197492957f, 0.0036133357789367437f, 0.0046445997431874275f, 0.0036743665114045143f, 0.004070150665938854f, 0.004796295426785946f, 0.003529577050358057f, 0.004078275058418512f, 0.003313695080578327f, 0.00372267491184175f, 0.003829119261354208f, 0.004139485768973827f, 0.003807096742093563f, 0.0038347230292856693f, 0.004256701562553644f, 0.003739242907613516f, 0.004079480189830065f, 0.003476539393886924f, 0.00391760328784585f, 0.003968489822000265f, 0.004290092270821333f, 0.004200980067253113f, 0.004460223019123077f, 0.004418395459651947f, 0.003687529359012842f, 0.003523611929267645f, 0.0033852150663733482f, 0.0036666980013251305f, 0.004260655026882887f, 0.004120579920709133f, 0.004009151831269264f, 0.0041662342846393585f, 0.004531539510935545f, 0.003274200949817896f, 0.0033758962526917458f, 0.004023952875286341f, 0.0034581550862640142f, 0.0042440989054739475f, 0.0034571767318993807f, 0.004275742452591658f, 0.004220666829496622f, 0.004107942804694176f, 0.003993164747953415f, 0.003346153534948826f, 0.0035005698446184397f, 0.004780557006597519f, 0.004018235020339489f, 0.004390782210975885f, 0.00398847833275795f, 0.004307212773710489f, 0.004202365409582853f, 0.00340537098236382f, 0.003927948884665966f, 0.0036701818462461233f, 0.003573576221242547f, 0.003931048791855574f, 0.004975494462996721f, 0.00381484511308372f, 0.004890793934464455f, 0.003491570008918643f, 0.003261100733652711f, 0.0030058708507567644f, 0.005496637895703316f, 0.0033379399683326483f, 0.0038175827357918024f, 0.0036159625742584467f, 0.003637984860688448f, 0.0035159753169864416f, 0.00324871763586998f, 0.004380849190056324f, 0.0036818566732108593f, 0.003637211862951517f, 0.0048069581389427185f, 0.004609852097928524f, 0.0036465362645685673f, 0.005013643763959408f, 0.003448591800406575f, 0.00363463768735528f, 0.004400790669023991f, 0.003287394531071186f, 0.0035712255630642176f, 0.004873211961239576f, 0.0042975833639502525f, 0.004599302541464567f, 0.003351554973050952f, 0.003406153293326497f, 0.003560504177585244f, 0.0033998030703514814f, 0.0035026539117097855f, 0.004234550055116415f, 0.004734693095088005f, 0.003223856445401907f, 0.0030626070220023394f, 0.004129404202103615f);
static const ai_layer_format_type _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.0472763292491436f;
static const ai_float _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.12080437690019608f;
static const ai_float _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004034767393022776f, 0.003215482458472252f, 0.003656241111457348f, 0.003064208198338747f, 0.004421012010425329f, 0.0032864001113921404f, 0.004702374804764986f, 0.0032223942689597607f, 0.0036878392565995455f, 0.0033594367559999228f, 0.003786221845075488f, 0.0037695716600865126f, 0.0035037046764045954f, 0.0033742079976946115f, 0.0030830162577331066f, 0.0029354842845350504f, 0.00405856454744935f, 0.0031853630207479f, 0.004776382353156805f, 0.004398736637085676f, 0.0038539820816367865f, 0.003061325754970312f, 0.003740479238331318f, 0.003301595337688923f, 0.0037967246025800705f, 0.0035581986885517836f, 0.0036386423744261265f, 0.0036054591182619333f, 0.003447405993938446f, 0.002499287948012352f, 0.003209237474948168f, 0.003848993917927146f, 0.003425431903451681f, 0.0031343139708042145f, 0.003406332340091467f, 0.004827932920306921f, 0.004504010081291199f, 0.004684883635491133f, 0.0029522087424993515f, 0.002462151926010847f, 0.0032631740905344486f, 0.0036341079976409674f, 0.0030689630657434464f, 0.00340205617249012f, 0.003992181271314621f, 0.0030250796116888523f, 0.00416846526786685f, 0.0032072276808321476f, 0.003331216052174568f, 0.003995720762759447f, 0.004138566553592682f, 0.00321274995803833f, 0.004051904194056988f, 0.003334871493279934f, 0.0031645651906728745f, 0.0032283880282193422f, 0.002864511450752616f, 0.0034253993071615696f, 0.003258839715272188f, 0.0034445126075297594f, 0.0031435461714863777f, 0.003338074078783393f, 0.003500386606901884f, 0.0036716812755912542f, 0.003468372393399477f, 0.0040001277811825275f, 0.003269513137638569f, 0.00381488143466413f, 0.00324075436219573f, 0.003507107263430953f, 0.0038992930203676224f, 0.002362377243116498f, 0.003061083611100912f, 0.0032609906047582626f, 0.0042922175489366055f, 0.003436169121414423f, 0.002926103537902236f, 0.0037059823516756296f, 0.003181534819304943f, 0.00381512101739645f, 0.003325039753690362f, 0.0031918713357299566f, 0.00420800969004631f, 0.004040687810629606f, 0.0037423260509967804f, 0.003300130134448409f, 0.0033833181951195f, 0.003985926974564791f, 0.00480679702013731f, 0.003287653671577573f, 0.0034839792642742395f, 0.0035761892795562744f, 0.0036393923219293356f, 0.0037292693741619587f, 0.002668034750968218f, 0.0038620014674961567f, 0.004274710547178984f, 0.004130164626985788f, 0.004672644194215536f, 0.0032052244059741497f, 0.0032840720377862453f, 0.004677531309425831f, 0.004023667890578508f, 0.0038240954745560884f, 0.0030212874989956617f, 0.0035956345964223146f, 0.00422836234793067f, 0.003351216670125723f, 0.0042642150074243546f, 0.004235956352204084f, 0.0033464215230196714f, 0.004009948577731848f, 0.003420196007937193f, 0.004167443141341209f, 0.003201625542715192f, 0.003474499098956585f, 0.00315328361466527f, 0.003303456585854292f, 0.002907917834818363f, 0.00417093513533473f, 0.002798729110509157f, 0.003552495501935482f, 0.003822044702246785f, 0.003827882232144475f, 0.0035683484748005867f, 0.003677720669656992f, 0.0035991657059639692f, 0.002774228109046817f, 0.0032203886657953262f, 0.0029727232176810503f, 0.0033451123163104057f, 0.0038766402285546064f, 0.003224576124921441f, 0.003975909668952227f, 0.0032095902133733034f, 0.0041809375397861f, 0.0037295122165232897f, 0.0027497706469148397f, 0.003841817146167159f, 0.003841045079752803f, 0.002741297474130988f, 0.0035544936545193195f, 0.004638178274035454f, 0.0044485824182629585f, 0.0030928754713386297f, 0.003493781201541424f, 0.0036401061806827784f, 0.00296011776663363f, 0.0030228658579289913f, 0.004273043479770422f, 0.0032132130581885576f, 0.0028998134657740593f, 0.0027270419523119926f, 0.0038056971970945597f, 0.004404108040034771f, 0.002745845355093479f, 0.00345103838481009f, 0.0037308132741600275f, 0.0033510569483041763f, 0.003198556136339903f, 0.0036050810012966394f, 0.0037762762513011694f, 0.002993769710883498f, 0.004565428476780653f, 0.004641174804419279f, 0.0038903956301510334f, 0.0028154845349490643f, 0.0036472142674028873f, 0.004629605449736118f, 0.003685091622173786f, 0.002779180184006691f, 0.0035756025463342667f, 0.002845104318112135f, 0.0038554524071514606f, 0.003885796759277582f, 0.00464800326153636f, 0.004005372989922762f, 0.0038546903524547815f, 0.004523925948888063f, 0.0030394243076443672f, 0.003815898671746254f, 0.003815384116023779f, 0.00528288260102272f, 0.0030110564548522234f, 0.004262214060872793f, 0.0043004900217056274f, 0.0034685120917856693f, 0.00432693911716342f, 0.0033053553197532892f, 0.003381343325600028f, 0.0037049059756100178f, 0.0035706718917936087f, 0.0031597595661878586f, 0.0034572358708828688f, 0.004075820557773113f, 0.00307617150247097f, 0.004124899860471487f, 0.003305802121758461f, 0.003164878813549876f, 0.0030708415433764458f, 0.0029818848706781864f, 0.003216253826394677f, 0.0036433888599276543f, 0.0038909113500267267f, 0.0048268698155879974f, 0.0026123810093849897f, 0.0029985501896589994f, 0.003224003594368696f, 0.0026893378235399723f, 0.0032689596991986036f, 0.0038923248648643494f, 0.004158093594014645f, 0.004068270791321993f, 0.0028402991592884064f, 0.003981563728302717f, 0.0039824810810387135f, 0.0045953113585710526f, 0.0035544149577617645f, 0.003937034867703915f, 0.00413348525762558f, 0.004077072720974684f, 0.003356554312631488f, 0.003169354749843478f, 0.003683655057102442f, 0.00386430392973125f, 0.003582543460652232f, 0.0034656813368201256f, 0.0035731822717934847f, 0.0037822274025529623f, 0.0036417178343981504f, 0.0033288870472460985f, 0.0032259286381304264f, 0.00381063693203032f, 0.003273944603279233f, 0.0036930651403963566f, 0.0026926971040666103f, 0.003222825238481164f, 0.003449440700933337f, 0.005215836223214865f, 0.003649491351097822f, 0.003449187381193042f, 0.0035612182691693306f, 0.00326431542634964f, 0.003351913532242179f, 0.0033486413303762674f, 0.0046656387858092785f, 0.003272307338193059f, 0.003460254520177841f, 0.004135007504373789f, 0.003597875591367483f, 0.003626670688390732f, 0.003079255810007453f, 0.0029584597796201706f, 0.0031031761318445206f, 0.0041953567415475845f, 0.003010904649272561f);
static const ai_layer_format_type _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.0472121387720108f;
static const ai_i8 _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 64;
static const ai_u16 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_dilation_H_const_u16 = 64;
static const ai_size _separation_separation_0_separation_0_6_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.014329338446259499f;
static const ai_i8 _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.014329338446259499f;
static const ai_float _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.019286714494228363f;
static const ai_float _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004009195137768984f, 0.0038874202873557806f, 0.004091576207429171f, 0.00413137674331665f, 0.004731353372335434f, 0.0033513756934553385f, 0.004296273458749056f, 0.003625305136665702f, 0.0035684346221387386f, 0.0034721349366009235f, 0.0033900043927133083f, 0.0035233853850513697f, 0.003469840157777071f, 0.003923626616597176f, 0.004408355802297592f, 0.004927152302116156f, 0.003860061289742589f, 0.0034390557557344437f, 0.0035515606869012117f, 0.004450035281479359f, 0.004929393995553255f, 0.003961396869271994f, 0.003878733841702342f, 0.0032417988404631615f, 0.003980643581598997f, 0.004300309810787439f, 0.003927289508283138f, 0.004406202118843794f, 0.004176699556410313f, 0.0031246922444552183f, 0.0047583552077412605f, 0.004396765027195215f, 0.004028506111353636f, 0.003940904047340155f, 0.003667950863018632f, 0.0035667940974235535f, 0.003674027044326067f, 0.0035279563162475824f, 0.004291072022169828f, 0.003743720008060336f, 0.003560007782652974f, 0.004376587923616171f, 0.003478716593235731f, 0.0032682085875421762f, 0.0037481060717254877f, 0.003960605710744858f, 0.0035023135133087635f, 0.004069043789058924f, 0.004130439832806587f, 0.0031206102576106787f, 0.00408364599570632f, 0.003265674225986004f, 0.004144590348005295f, 0.005244762171059847f, 0.0033980102743953466f, 0.0041492413729429245f, 0.005068706814199686f, 0.003139125881716609f, 0.003542541991919279f, 0.003476871410384774f, 0.0031546219252049923f, 0.0038473070599138737f, 0.0035229891072958708f, 0.005430181976407766f, 0.003337167901918292f, 0.003632528008893132f, 0.004106058273464441f, 0.003988557495176792f, 0.0036635035648941994f, 0.00392098817974329f, 0.004366069100797176f, 0.003953507635742426f, 0.004050080664455891f, 0.003922124393284321f, 0.0044482103548944f, 0.0032090775202959776f, 0.003710246877744794f, 0.0034631872549653053f, 0.003919109236449003f, 0.003203422762453556f, 0.003865980077534914f, 0.004223455674946308f, 0.0039060725830495358f, 0.004314827732741833f, 0.004027148708701134f, 0.0038663730956614017f, 0.0033696983009576797f, 0.004384400323033333f, 0.004501827992498875f, 0.0036686479579657316f, 0.003959628287702799f, 0.00414256239309907f, 0.0038205489981919527f, 0.0033471041824668646f, 0.004044702742248774f, 0.0036144559271633625f, 0.0058241649530828f, 0.0035498151555657387f, 0.003602435812354088f, 0.0035863977391272783f, 0.003735512727871537f, 0.003975404892116785f, 0.005359059665352106f, 0.004210284445434809f, 0.004354133270680904f, 0.004198886454105377f, 0.0038813643623143435f, 0.004316220059990883f, 0.0041196029633283615f, 0.004163375589996576f, 0.003927286248654127f, 0.0037752180360257626f, 0.003927143290638924f, 0.005046473816037178f, 0.004057134035974741f, 0.004480714909732342f, 0.0034747302997857332f, 0.0033908216282725334f, 0.003385799704119563f, 0.003775630611926317f, 0.0037949136458337307f, 0.0038191042840480804f, 0.004317059181630611f, 0.003937292844057083f, 0.003812100738286972f, 0.0038415861781686544f, 0.0036949380300939083f, 0.005012118257582188f);
static const ai_layer_format_type _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.04805484041571617f;
static const ai_float _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.11825910955667496f;
static const ai_float _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004068693146109581f, 0.00434117903932929f, 0.002986216451972723f, 0.004237989895045757f, 0.003595774294808507f, 0.0032892280723899603f, 0.0033874097280204296f, 0.004251645412296057f, 0.0038795277941972017f, 0.003964479546993971f, 0.0037052794359624386f, 0.0031843034084886312f, 0.0034414944238960743f, 0.0033971962984651327f, 0.0035249176435172558f, 0.003668377175927162f, 0.004127762746065855f, 0.003279204946011305f, 0.003671870566904545f, 0.0030072343070060015f, 0.0032892264425754547f, 0.003957245498895645f, 0.0032012842129915953f, 0.004211928229779005f, 0.003433397738263011f, 0.0030395323410630226f, 0.003645691554993391f, 0.0032803777139633894f, 0.003062570933252573f, 0.003975930158048868f, 0.0029495912604033947f, 0.003780282335355878f, 0.0038961335085332394f, 0.0033892367500811815f, 0.0035302615724503994f, 0.0036755467299371958f, 0.0031249334570020437f, 0.004477012902498245f, 0.0034874205011874437f, 0.003489350900053978f, 0.0035027156118303537f, 0.0030323488172143698f, 0.0034624559339135885f, 0.004108476918190718f, 0.0034243164118379354f, 0.0035518710501492023f, 0.0036519437562674284f, 0.0033211286645382643f, 0.0035933461040258408f, 0.0036532548256218433f, 0.003026549704372883f, 0.003247602144256234f, 0.0032526880968362093f, 0.005445570219308138f, 0.0030601758044213057f, 0.00433959998190403f, 0.0042085046879947186f, 0.004055601544678211f, 0.00310850259847939f, 0.0032123459968715906f, 0.00301168579608202f, 0.00342934369109571f, 0.0030860346741974354f, 0.003886789083480835f, 0.004170428495854139f, 0.0032858785707503557f, 0.004124130122363567f, 0.0033535549882799387f, 0.0032153103966265917f, 0.0035214447416365147f, 0.003374168649315834f, 0.002905819332227111f, 0.0036912919022142887f, 0.00410769646987319f, 0.003600748721510172f, 0.004551777616143227f, 0.004321942571550608f, 0.0036190063692629337f, 0.0031134148593991995f, 0.003786031622439623f, 0.004228294361382723f, 0.0036542348098009825f, 0.0033156913705170155f, 0.003145904280245304f, 0.0034481354523450136f, 0.003829485969617963f, 0.003402970964089036f, 0.003582393517717719f, 0.0034586971160024405f, 0.0030222865752875805f, 0.004324121866375208f, 0.003307162784039974f, 0.005187814123928547f, 0.003654677188023925f, 0.0029959343373775482f, 0.004188270308077335f, 0.0039026655722409487f, 0.002921447390690446f, 0.0030284340027719736f, 0.0034796237014234066f, 0.0033447975292801857f, 0.003937191795557737f, 0.00357501907274127f, 0.0035170353949069977f, 0.003177628619596362f, 0.004218270070850849f, 0.0032747872173786163f, 0.004485133569687605f, 0.003291859058663249f, 0.003134955419227481f, 0.003401012858375907f, 0.003109702607616782f, 0.0032036073971539736f, 0.003405892988666892f, 0.0035033447202295065f, 0.0035960013046860695f, 0.004264927469193935f, 0.004358071833848953f, 0.003205078188329935f, 0.0034696294460445642f, 0.0039009901229292154f, 0.003183067310601473f, 0.0049836114048957825f, 0.00341707281768322f, 0.0035129287280142307f, 0.003478103782981634f, 0.0037029131781309843f, 0.00297317816875875f, 0.003746236441656947f, 0.0036386074498295784f, 0.0036881654523313046f, 0.00296596041880548f, 0.0034821112640202045f, 0.003490026341751218f, 0.0041894433088600636f, 0.002879549516364932f, 0.0032907600980252028f, 0.004061045590788126f, 0.0040032216347754f, 0.0035942443646490574f, 0.0032520554959774017f, 0.0038206337485462427f, 0.003678705543279648f, 0.003309523919597268f, 0.003850103821605444f, 0.003005792386829853f, 0.0030892756767570972f, 0.0028806650079786777f, 0.0038729007355868816f, 0.004508533515036106f, 0.003490123199298978f, 0.004149926360696554f, 0.003370103659108281f, 0.004073735326528549f, 0.0033314062748104334f, 0.0036609861999750137f, 0.0037559354677796364f, 0.0027514472603797913f, 0.0033994840923696756f, 0.0038495163898915052f, 0.004130337852984667f, 0.0033053013030439615f, 0.0035572699271142483f, 0.0033625420182943344f, 0.0039329929277300835f, 0.003262054640799761f, 0.0032246606424450874f, 0.003729070769622922f, 0.0038447645492851734f, 0.0033510304056108f, 0.004369172267615795f, 0.004018240608274937f, 0.004073119256645441f, 0.0042618876323103905f, 0.0032466212287545204f, 0.003345832461491227f, 0.003683708608150482f, 0.003751284908503294f, 0.003933309111744165f, 0.003889596788212657f, 0.00348075688816607f, 0.003551576752215624f, 0.004008209798485041f, 0.004838813096284866f, 0.004479122813791037f, 0.003051220905035734f, 0.004331760108470917f, 0.0044285599142313f, 0.003948619589209557f, 0.004034949466586113f, 0.004084749147295952f, 0.0037135358434170485f, 0.003690084209665656f, 0.003350821090862155f, 0.003790656803175807f, 0.003374964464455843f, 0.003760883817449212f, 0.0032584797590970993f, 0.004459576681256294f, 0.003676637774333358f, 0.0034057442098855972f, 0.003426930634304881f, 0.0038712394889444113f, 0.0037161277141422033f, 0.0031346429605036974f, 0.004198197275400162f, 0.0038637900725007057f, 0.0048528993502259254f, 0.0038799948524683714f, 0.0034591120202094316f, 0.0038521052338182926f, 0.0034224935807287693f, 0.0034203168470412493f, 0.00348162604495883f, 0.0031204181723296642f, 0.0035113138146698475f, 0.0034145412500947714f, 0.0038624415174126625f, 0.003881903598085046f, 0.003084187861531973f, 0.0037138797342777252f, 0.0035523241385817528f, 0.003594005713239312f, 0.003328298917040229f, 0.003619915107265115f, 0.004760719370096922f, 0.003768184455111623f, 0.003656732151284814f, 0.003344060853123665f, 0.004844512790441513f, 0.0030384359415620565f, 0.0036281088832765818f, 0.0035349244717508554f, 0.0033877871464937925f, 0.004275178071111441f, 0.003916749265044928f, 0.003049322869628668f, 0.003274694550782442f, 0.0033190231770277023f, 0.0037831382360309362f, 0.003862843383103609f, 0.004156182520091534f, 0.004027705639600754f, 0.00343783525750041f, 0.0037216960918158293f, 0.0036046449095010757f, 0.0034535445738583803f, 0.0034763291478157043f, 0.0030597278382629156f, 0.003687587333843112f, 0.0037928286474198103f, 0.0028375459369271994f, 0.0031078867614269257f, 0.002991231856867671f, 0.003346255049109459f, 0.003338634269312024f);
static const ai_layer_format_type _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_shape_h_const_u16 = 3;
static const ai_i32 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_float _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.019568152725696564f;
static const ai_float _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0017534386133775115f, 0.001609497470781207f, 0.001189309055916965f, 0.0016175346681848168f, 0.001362323178909719f, 0.0015954646514728665f, 0.0015687573468312621f, 0.00144330901093781f, 0.001534759532660246f, 0.0013163647381588817f, 0.0015085694612935185f, 0.001242773956619203f, 0.001441469881683588f, 0.0013804143527522683f, 0.001548107131384313f, 0.0022999118082225323f, 0.0015672872541472316f, 0.0014648017240688205f, 0.001496457727625966f, 0.0014674263074994087f, 0.001493397168815136f, 0.0014640719164162874f, 0.0020636955741792917f, 0.00125002465210855f, 0.001743242028169334f, 0.0012221875367686152f, 0.0013049871195107698f, 0.0014382381923496723f, 0.0011255283607169986f, 0.001370611134916544f, 0.0015430232742801309f, 0.001330337836407125f, 0.0015874475939199328f, 0.0016209803288802505f, 0.0018718399805948138f, 0.0014620183501392603f, 0.0015982340555638075f, 0.0011571826180443168f, 0.0019651157781481743f, 0.0012443275190889835f, 0.001512389280833304f, 0.0014993735821917653f, 0.0010967099806293845f, 0.0014724143547937274f, 0.001717720297165215f, 0.0016113631427288055f, 0.0015616829041391611f, 0.0016755969263613224f, 0.0017089626053348184f, 0.0013441159389913082f, 0.0013560204533860087f, 0.0014132148353382945f, 0.0016687777824699879f, 0.001818170421756804f, 0.0013529590796679258f, 0.0013255865778774023f, 0.0015590032562613487f, 0.001272686175070703f, 0.0019786483608186245f, 0.0016941585345193744f, 0.0013186860596761107f, 0.001363784889690578f, 0.0014160670107230544f, 0.001699707587249577f, 0.0017637417186051607f, 0.0016658819513395429f, 0.0013804316986352205f, 0.0018405920127406716f, 0.0017912884941324592f, 0.001118553918786347f, 0.0011759258341044188f, 0.0010064831003546715f, 0.0014442269457504153f, 0.002258840948343277f, 0.0015300250379368663f, 0.002008600626140833f, 0.0011910785688087344f, 0.00112222193274647f, 0.0017151456559076905f, 0.0017124416772276163f, 0.002050537383183837f, 0.001578854164108634f, 0.0018649216508492827f, 0.0015924962935969234f, 0.0012109994422644377f, 0.0018104631453752518f, 0.0015851525822654366f, 0.0012217918410897255f, 0.0022242460399866104f, 0.0015728907892480493f, 0.0012901094742119312f, 0.002177254995331168f, 0.0016829707892611623f, 0.001848496263846755f, 0.001317014335654676f, 0.001465035486035049f, 0.001282185548916459f, 0.0013783599715679884f, 0.0014833160676062107f, 0.0018262516241520643f, 0.001322358613833785f, 0.0011904140701517463f, 0.0018921663286164403f, 0.0024896529503166676f, 0.0015376086812466383f, 0.001825607381761074f, 0.0015483611496165395f, 0.0018489061621949077f, 0.0012993788113817573f, 0.0015111550455912948f, 0.001235690084286034f, 0.0014267307706177235f, 0.001272097579203546f, 0.0015108546940609813f, 0.0015962541801854968f, 0.001163276145234704f, 0.0021044572349637747f, 0.0018094066763296723f, 0.001701623434200883f, 0.0015707006677985191f, 0.0016095041064545512f, 0.0020175424870103598f, 0.0011388097191229463f, 0.0015178308822214603f, 0.0018761178944259882f, 0.0012498667929321527f, 0.0012647198745980859f, 0.0017765859374776483f, 0.0018813200294971466f, 0.0017821238143369555f, 0.0022852516267448664f, 0.0016855507856234908f, 0.0015126751968637109f, 0.0013527045957744122f, 0.0015986505895853043f, 0.00166026980150491f, 0.0012632070574909449f, 0.002049182541668415f, 0.001417628605850041f, 0.0013527104165405035f, 0.0017131729982793331f, 0.0015019411221146584f, 0.0019565944094210863f, 0.0019446049118414521f, 0.00188806455116719f, 0.001437683473341167f, 0.0019670117180794477f, 0.0012306574499234557f, 0.0016942130168899894f, 0.0018673669546842575f, 0.0013928418047726154f, 0.001255337498150766f, 0.0015655291499570012f, 0.0012474763207137585f, 0.0013864323263987899f, 0.0015754332998767495f, 0.0018507110653445125f, 0.0012537522707134485f, 0.0015339567326009274f, 0.0016132864402607083f, 0.0016294911038130522f, 0.0016509628621861339f, 0.0015211343998089433f, 0.0015120464377105236f, 0.0015493062091991305f, 0.0014540207339450717f, 0.0015910840593278408f, 0.0013758032582700253f, 0.0020476633217185736f, 0.002174519933760166f, 0.0013747677439823747f, 0.0013493234291672707f, 0.002037803875282407f, 0.0010929811978712678f, 0.0015436966205015779f, 0.0021233262959867716f, 0.0016644715797156096f, 0.0018984744092449546f, 0.0021538599394261837f, 0.0013604967389255762f, 0.0018550771055743098f, 0.0016707382164895535f, 0.0021538122091442347f, 0.0015676614129915833f, 0.0016750575741752982f, 0.001232834067195654f, 0.0022239969111979008f, 0.001566314254887402f, 0.0011978484690189362f, 0.001841002725996077f, 0.0012619004119187593f, 0.0015629981644451618f, 0.0017995483940467238f, 0.0024358138907700777f, 0.0013405983336269855f, 0.0011560656130313873f, 0.001286293612793088f, 0.0017534195212647319f, 0.0013666395097970963f, 0.0017326950328424573f, 0.00165299023501575f, 0.0014678334118798375f, 0.0019901315681636333f, 0.0011269979877397418f, 0.0016421152977272868f, 0.0016723239095881581f, 0.00123763142619282f, 0.0019760592840611935f, 0.001545664039440453f, 0.0012413463555276394f, 0.002112695714458823f, 0.0014573618536815047f, 0.0015512724639847875f, 0.0016661641420796514f, 0.0018431885400786996f, 0.0014014736516401172f, 0.0014733790885657072f, 0.0015395480440929532f, 0.001868227613158524f, 0.0017040458042174578f, 0.0014903019182384014f, 0.0015946989879012108f, 0.001175476354546845f, 0.0011333777802065015f, 0.0018271927256137133f, 0.002134103560820222f, 0.0015783861745148897f, 0.0016639791429042816f, 0.001673037651926279f, 0.0019457100424915552f, 0.0015498094726353884f, 0.0009704901021905243f, 0.0013534100726246834f, 0.001476597273722291f, 0.0015624858206138015f, 0.0014459816738963127f, 0.0020365724340081215f, 0.0017462122486904263f, 0.0014160446589812636f, 0.0013108986895531416f, 0.0014372934820130467f, 0.001638044253922999f, 0.0012048714561387897f, 0.0011100301053375006f, 0.0015419402625411749f, 0.0012560681207105517f, 0.0010969711001962423f, 0.0017626278568059206f, 0.0014667510986328125f, 0.0017524667782709002f, 0.0015467889606952667f, 0.0019254651851952076f, 0.0015935210976749659f, 0.0013109557330608368f, 0.0017855004407465458f, 0.0017994883237406611f);
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;

static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.019568152725696564f;
static const ai_float _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.029892783612012863f;
static const ai_float _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.005418709944933653f, 0.003980239853262901f, 0.005170881282538176f, 0.004025967791676521f, 0.004372728522866964f, 0.0045515401288867f, 0.0036928639747202396f, 0.0038292999379336834f, 0.004135234747081995f, 0.004664404783397913f, 0.0038824996445327997f, 0.003952089697122574f, 0.004751007538288832f, 0.004239562898874283f, 0.0038788344245404005f, 0.003652561455965042f, 0.003291203873232007f, 0.004565264098346233f, 0.0036310425493866205f, 0.004428722430020571f, 0.00486012315377593f, 0.003937698435038328f, 0.0035653337836265564f, 0.004098867066204548f, 0.004766640719026327f, 0.0043706330470740795f, 0.004061540123075247f, 0.0035852461587637663f, 0.004738912917673588f, 0.0036938225384801626f, 0.004124125000089407f, 0.003573912661522627f, 0.0037365045864135027f, 0.004904367029666901f, 0.004272163845598698f, 0.003268255852162838f, 0.004503649193793535f, 0.004758311435580254f, 0.004229045007377863f, 0.0045510330237448215f, 0.004121867939829826f, 0.004362328909337521f, 0.0037418545689433813f, 0.004228897392749786f, 0.004490604158490896f, 0.003066751640290022f, 0.004614766221493483f, 0.0036151669919490814f, 0.003857806557789445f, 0.004281383007764816f, 0.003739568404853344f, 0.003649680642411113f, 0.0038628787733614445f, 0.0035546808503568172f, 0.004353921394795179f, 0.0032724360935389996f, 0.004128168802708387f, 0.004511382430791855f, 0.0044623748399317265f, 0.0037967031821608543f, 0.004191771615296602f, 0.004770140163600445f, 0.00454604160040617f, 0.004009113647043705f, 0.004578080959618092f, 0.0032121643889695406f, 0.004370511509478092f, 0.004115114454180002f, 0.004604707472026348f, 0.0038322610780596733f, 0.005339138209819794f, 0.004369368311017752f, 0.004241312853991985f, 0.005080148112028837f, 0.00355157139711082f, 0.0036106272600591183f, 0.004816714208573103f, 0.003753663506358862f, 0.0052079022862017155f, 0.004744234029203653f, 0.004361467435956001f, 0.004239371977746487f, 0.0038375621661543846f, 0.004781890660524368f, 0.003829896217212081f, 0.003912001382559538f, 0.004208381753414869f, 0.0042312294244766235f, 0.004561536479741335f, 0.005542384460568428f, 0.005393453873693943f, 0.0038555727805942297f, 0.004804940894246101f, 0.0035701761953532696f, 0.004886419977992773f, 0.004032681696116924f, 0.0039160894230008125f, 0.004013816826045513f, 0.003143285633996129f, 0.003978359512984753f, 0.0050021070055663586f, 0.003734403057023883f, 0.004156057722866535f, 0.0038147808518260717f, 0.004451069049537182f, 0.0034665146376937628f, 0.004544375464320183f, 0.004524415824562311f, 0.003466150490567088f, 0.0029752389527857304f, 0.0037345977034419775f, 0.003950571175664663f, 0.00433565117418766f, 0.004813953302800655f, 0.004481565672904253f, 0.0038765287026762962f, 0.0030771326273679733f, 0.00352280680090189f, 0.003794971155002713f, 0.00400290684774518f, 0.00352790136821568f, 0.004011998418718576f, 0.0039019030518829823f, 0.0042361905798316f, 0.003265033010393381f, 0.004605469293892384f, 0.003561389399692416f, 0.004394138231873512f);
static const ai_layer_format_type _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.05581321939826012f;
static const ai_float _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.14793993532657623f;
static const ai_float _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.003257191041484475f, 0.003144321497529745f, 0.00422770157456398f, 0.004119737073779106f, 0.0037573901936411858f, 0.003591492073610425f, 0.003109677927568555f, 0.003497065743431449f, 0.0033409185707569122f, 0.0037918230518698692f, 0.003165635745972395f, 0.003994404338300228f, 0.0038981742691248655f, 0.0045890542678534985f, 0.0032081520184874535f, 0.005557758267968893f, 0.003345165168866515f, 0.003548272652551532f, 0.0032386891543865204f, 0.0035502398386597633f, 0.004056890029460192f, 0.003754348261281848f, 0.003248461987823248f, 0.0031723955180495977f, 0.003912033513188362f, 0.003483533626422286f, 0.003174505429342389f, 0.0037536905147135258f, 0.0038649209309369326f, 0.003318944713100791f, 0.002870474709197879f, 0.0031193839386105537f, 0.0035100337117910385f, 0.003186749527230859f, 0.0026267031207680702f, 0.0042508612386882305f, 0.004491831641644239f, 0.0037846548948436975f, 0.0026252283714711666f, 0.003810001304373145f, 0.0028218235820531845f, 0.0029969813767820597f, 0.00389237143099308f, 0.0030040848068892956f, 0.004164503421634436f, 0.003338290611281991f, 0.0029140699189156294f, 0.003984780516475439f, 0.003287247149273753f, 0.004151760134845972f, 0.0036694949958473444f, 0.003600331488996744f, 0.003584317397326231f, 0.003169300267472863f, 0.0033426592126488686f, 0.004354755859822035f, 0.003569875145331025f, 0.003824762301519513f, 0.0030762851238250732f, 0.003818509401753545f, 0.0035245749168097973f, 0.00425372738391161f, 0.0033232634887099266f, 0.003664799965918064f, 0.003464412409812212f, 0.003397546708583832f, 0.0033570954110473394f, 0.003215288743376732f, 0.0027740567456930876f, 0.0035207204055041075f, 0.003920737653970718f, 0.0036993324756622314f, 0.003568121697753668f, 0.003960257861763239f, 0.0038028026465326548f, 0.003487445879727602f, 0.002646925626322627f, 0.003111155005171895f, 0.003599452320486307f, 0.003254712326452136f, 0.003703254973515868f, 0.0033214117866009474f, 0.003653495106846094f, 0.003311102744191885f, 0.003015807829797268f, 0.0034806434996426105f, 0.0034273071214556694f, 0.0034411833621561527f, 0.003115998115390539f, 0.0035389855038374662f, 0.0025163788814097643f, 0.004709889180958271f, 0.0033657089807093143f, 0.0037412182427942753f, 0.0030742576345801353f, 0.0033258029725402594f, 0.004000355023890734f, 0.0038917402271181345f, 0.0036099080462008715f, 0.004357561934739351f, 0.002948910463601351f, 0.0030996622517704964f, 0.0032392728608101606f, 0.003332441672682762f, 0.004146377556025982f, 0.0030822521075606346f, 0.002909179776906967f, 0.005554788745939732f, 0.004114639945328236f, 0.004501986317336559f, 0.004218457266688347f, 0.003589163301512599f, 0.0037387486081570387f, 0.004429859109222889f, 0.0038332343101501465f, 0.0036195600405335426f, 0.00353230070322752f, 0.003430926939472556f, 0.004913497716188431f, 0.0030084005557000637f, 0.003446600865572691f, 0.005092226434499025f, 0.004314824473112822f, 0.004904696252197027f, 0.0040894742123782635f, 0.002669731853529811f, 0.003412343794479966f, 0.0030812963377684355f, 0.00333201396279037f, 0.003460482694208622f, 0.0033626991789788008f, 0.0038403437938541174f, 0.003390153869986534f, 0.0026837943587452173f, 0.003547200933098793f, 0.0036653729621320963f, 0.0030804413836449385f, 0.0033709893468767405f, 0.0035571621265262365f, 0.00330003397539258f, 0.0035527318250387907f, 0.003472529584541917f, 0.00430637039244175f, 0.0034994755405932665f, 0.0030766569543629885f, 0.003850644687190652f, 0.003006056882441044f, 0.0031050622928887606f, 0.003659324487671256f, 0.003958328161388636f, 0.0030578086152672768f, 0.002603981178253889f, 0.004335668403655291f, 0.003369287122040987f, 0.0042654164135456085f, 0.003086030948907137f, 0.0034978766925632954f, 0.0034341018181294203f, 0.003521641716361046f, 0.0030896333046257496f, 0.003804068313911557f, 0.003777014324441552f, 0.002877693623304367f, 0.004065699875354767f, 0.004031128250062466f, 0.003411615500226617f, 0.00421730475500226f, 0.004787185695022345f, 0.003999745473265648f, 0.00302303908392787f, 0.0035906294360756874f, 0.002739290939643979f, 0.003144715214148164f, 0.0043767900206148624f, 0.0035436053294688463f, 0.003414368722587824f, 0.003347253194078803f, 0.003112948266789317f, 0.0037840018048882484f, 0.004170069471001625f, 0.00439076591283083f, 0.0033965660259127617f, 0.0034587604459375143f, 0.003168155439198017f, 0.0036526410840451717f, 0.003406175412237644f, 0.0029611072968691587f, 0.0035373230930417776f, 0.004322327673435211f, 0.0038596256636083126f, 0.003354427171871066f, 0.003723550820723176f, 0.004383795894682407f, 0.004540010821074247f, 0.0035035270266234875f, 0.003155217505991459f, 0.0038400012999773026f, 0.0036950071807950735f, 0.0033761835657060146f, 0.004155430011451244f, 0.002875471720471978f, 0.0033870551269501448f, 0.003016677452251315f, 0.003718325635418296f, 0.0033446222078055143f, 0.0031758646946400404f, 0.003222818486392498f, 0.004919449333101511f, 0.003304877784103155f, 0.003154112957417965f, 0.0038527538999915123f, 0.0036048812326043844f, 0.003937263507395983f, 0.0028417936991900206f, 0.0034873520489782095f, 0.004294118378311396f, 0.0029737467411905527f, 0.0031908852979540825f, 0.0033524688333272934f, 0.002925707260146737f, 0.003908115439116955f, 0.0034188893623650074f, 0.0033470375929027796f, 0.004101226571947336f, 0.004001932684332132f, 0.0028488975949585438f, 0.004078831523656845f, 0.004058855585753918f, 0.003967731259763241f, 0.005352573003619909f, 0.0032527593430131674f, 0.0032276734709739685f, 0.004267494659870863f, 0.0030930403154343367f, 0.0037930584512650967f, 0.0033013850916177034f, 0.0035635775420814753f, 0.0032129825558513403f, 0.0035809220280498266f, 0.005222011357545853f, 0.003310249652713537f, 0.004377564415335655f, 0.0030747228302061558f, 0.0033780185040086508f, 0.003226342611014843f, 0.0039279828779399395f, 0.0037343113217502832f, 0.0033399765379726887f, 0.0035542405676096678f, 0.003725022077560425f, 0.003394606988877058f, 0.0033138347789645195f, 0.003232337534427643f, 0.0038696492556482553f, 0.003644392592832446f, 0.0031199718359857798f);
static const ai_layer_format_type _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_i8 _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 2;
static const ai_u16 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_dilation_H_const_u16 = 2;
static const ai_size _separation_separation_1_separation_1_1_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.02350127324461937f;
static const ai_i8 _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.02350127324461937f;
static const ai_float _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.034068673849105835f;
static const ai_float _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004924214910715818f, 0.004309127107262611f, 0.00376784591935575f, 0.004228335339576006f, 0.004116616677492857f, 0.003116389038041234f, 0.00422713765874505f, 0.003805515356361866f, 0.0035508384462445974f, 0.0038491887971758842f, 0.003865657141432166f, 0.0037248902954161167f, 0.00388886290602386f, 0.0036019571125507355f, 0.0038963661063462496f, 0.00477062352001667f, 0.0036104898899793625f, 0.003506777109578252f, 0.003657640190795064f, 0.0033579717855900526f, 0.0039027067832648754f, 0.0039034734945744276f, 0.0038156374357640743f, 0.00493960315361619f, 0.0039087217301130295f, 0.003477169433608651f, 0.003966653719544411f, 0.004163092002272606f, 0.004175879526883364f, 0.003371609840542078f, 0.004096563905477524f, 0.003753520082682371f, 0.003928857389837503f, 0.004752938635647297f, 0.004208785016089678f, 0.004128778353333473f, 0.004407893400639296f, 0.004318242892622948f, 0.004493952263146639f, 0.0038288189098238945f, 0.004184671677649021f, 0.005072230007499456f, 0.0036800717934966087f, 0.0038750236853957176f, 0.004223921801894903f, 0.0032934541814029217f, 0.004386524669826031f, 0.004266978241503239f, 0.004495284985750914f, 0.0037408305797725916f, 0.003928935620933771f, 0.003952023107558489f, 0.004200813360512257f, 0.003943874500691891f, 0.004338942933827639f, 0.0040480000898242f, 0.0032444302923977375f, 0.004614673089236021f, 0.004936819430440664f, 0.004244640935212374f, 0.004123607650399208f, 0.0036800727248191833f, 0.004484298638999462f, 0.004225279204547405f, 0.0036111585795879364f, 0.00573772843927145f, 0.005092895124107599f, 0.003912962973117828f, 0.0033212124835699797f, 0.0034301201812922955f, 0.003952140919864178f, 0.003772221738472581f, 0.004103709012269974f, 0.00382282305508852f, 0.004362196661531925f, 0.004490477964282036f, 0.0035676108673214912f, 0.004080142360180616f, 0.004512075800448656f, 0.004108407534658909f, 0.004290060140192509f, 0.004476686008274555f, 0.004196261055767536f, 0.003962683491408825f, 0.00417802669107914f, 0.004510943312197924f, 0.004209443461149931f, 0.003568054176867008f, 0.003996395040303469f, 0.004493063315749168f, 0.004027904011309147f, 0.0037176990881562233f, 0.004002768080681562f, 0.0038988275919109583f, 0.004112833179533482f, 0.004630086477845907f, 0.004118341952562332f, 0.0038533899933099747f, 0.003575766459107399f, 0.0038356694858521223f, 0.0038290726952254772f, 0.003357399720698595f, 0.004123227670788765f, 0.004336307756602764f, 0.004796845372766256f, 0.004324258770793676f, 0.0039448123425245285f, 0.0035119715612381697f, 0.003617715323343873f, 0.004609133116900921f, 0.0035421717911958694f, 0.003384998068213463f, 0.003890147665515542f, 0.003699155058711767f, 0.004380804020911455f, 0.0047723473981022835f, 0.004521876107901335f, 0.0037842292804270983f, 0.00438726507127285f, 0.004408056847751141f, 0.004512661602348089f, 0.0032909088768064976f, 0.0036739585921168327f, 0.003746732836589217f, 0.003205566667020321f, 0.004633297678083181f, 0.003491645446047187f, 0.004726701881736517f);
static const ai_layer_format_type _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.06590548157691956f;
static const ai_float _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.15242455899715424f;
static const ai_float _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004003138281404972f, 0.0038683225866407156f, 0.003097136504948139f, 0.0032534010242670774f, 0.003949982579797506f, 0.00263044610619545f, 0.0032820706255733967f, 0.003424299182370305f, 0.004265148192644119f, 0.004473710432648659f, 0.0027562715113162994f, 0.002721423050388694f, 0.0025717122480273247f, 0.0027751100715249777f, 0.0028894313145428896f, 0.0026601485442370176f, 0.004331165459007025f, 0.004033136181533337f, 0.003455777419731021f, 0.0037831312511116266f, 0.0032579386606812477f, 0.0042011854238808155f, 0.003958308603614569f, 0.002626762492582202f, 0.005265028215944767f, 0.0036746119149029255f, 0.003501489292830229f, 0.0029594560619443655f, 0.0025573447346687317f, 0.0037699525710195303f, 0.0023931011091917753f, 0.003217441262677312f, 0.0026566958986222744f, 0.0028538249898701906f, 0.002032808493822813f, 0.0040376679971814156f, 0.002911895979195833f, 0.004476033616811037f, 0.0036895647644996643f, 0.0026044934056699276f, 0.003518779529258609f, 0.0029267712961882353f, 0.004509870894253254f, 0.0034197294153273106f, 0.0040840283036231995f, 0.003671728540211916f, 0.0053486209362745285f, 0.0035204009618610144f, 0.003633833723142743f, 0.0033013487700372934f, 0.0036196180153638124f, 0.003236551536247134f, 0.002957896562293172f, 0.003173324279487133f, 0.0026133127976208925f, 0.002586058573797345f, 0.0028100949712097645f, 0.002389444736763835f, 0.0042434497736394405f, 0.0037242169491946697f, 0.0036557966377586126f, 0.0034498705063015223f, 0.0035546969156712294f, 0.002852601232007146f, 0.0037895916029810905f, 0.004197791218757629f, 0.002460635732859373f, 0.0025483949575573206f, 0.0032766656950116158f, 0.004196692258119583f, 0.00294376234523952f, 0.003380735404789448f, 0.0026999476831406355f, 0.0031522673089057207f, 0.0026444767136126757f, 0.003961371723562479f, 0.003037370042875409f, 0.002869419287890196f, 0.003969087731093168f, 0.0029069294687360525f, 0.003766961395740509f, 0.003556319512426853f, 0.003180536674335599f, 0.004387544933706522f, 0.0036195802967995405f, 0.003425122704356909f, 0.0038479643408209085f, 0.0037967811804264784f, 0.004057972226291895f, 0.0039757112972438335f, 0.0035340446047484875f, 0.0038988227024674416f, 0.0027856938540935516f, 0.004100066609680653f, 0.0024321083910763264f, 0.0034889974631369114f, 0.0030573364347219467f, 0.003253520466387272f, 0.0035266010090708733f, 0.002433300483971834f, 0.003678864799439907f, 0.004440879449248314f, 0.004960956983268261f, 0.002858578460291028f, 0.0029452394228428602f, 0.004169516731053591f, 0.003769132075831294f, 0.004034762270748615f, 0.003126336494460702f, 0.0027006608434021473f, 0.0038847019895911217f, 0.0032762098126113415f, 0.0028583374805748463f, 0.002166593912988901f, 0.0025529740378260612f, 0.0040548257529735565f, 0.004672080744057894f, 0.0035354532301425934f, 0.004940291866660118f, 0.003969237674027681f, 0.0025274355430155993f, 0.0033487186301499605f, 0.004788996651768684f, 0.0041234251111745834f, 0.004375135526061058f, 0.0027845012955367565f, 0.004162073601037264f, 0.0030061868019402027f, 0.003926979377865791f, 0.0031459389720112085f, 0.003462298773229122f, 0.003235887736082077f, 0.003225924214348197f, 0.0029038316570222378f, 0.0026101949624717236f, 0.002568986499682069f, 0.0031700143590569496f, 0.0030812458135187626f, 0.00345546449534595f, 0.003246284555643797f, 0.0028444298077374697f, 0.0032146640587598085f, 0.0033768487628549337f, 0.00338944373652339f, 0.002937118522822857f, 0.0034388673957437277f, 0.002034513046965003f, 0.00296701118350029f, 0.002564302645623684f, 0.0025992635637521744f, 0.003199971280992031f, 0.0027660473715513945f, 0.0038028538692742586f, 0.0032663007732480764f, 0.003972523845732212f, 0.0029186448082327843f, 0.0035786593798547983f, 0.003158004954457283f, 0.003116050036624074f, 0.003538417164236307f, 0.0036459953989833593f, 0.003530841553583741f, 0.0032236163970083f, 0.003166642040014267f, 0.00356580619700253f, 0.0030887629836797714f, 0.003854136448353529f, 0.0033346768468618393f, 0.0037021348252892494f, 0.0034454648848623037f, 0.0032105932477861643f, 0.0023347814567387104f, 0.005532176699489355f, 0.0030612172558903694f, 0.0029870751313865185f, 0.004247928038239479f, 0.003106737742200494f, 0.0037016679998487234f, 0.004090083763003349f, 0.0028025915380567312f, 0.004734412766993046f, 0.004787937738001347f, 0.002524992683902383f, 0.003924017306417227f, 0.0033991257660090923f, 0.002760672476142645f, 0.002762545133009553f, 0.0024959412403404713f, 0.0035049242433160543f, 0.003806859953328967f, 0.0033701404463499784f, 0.0032607463654130697f, 0.0031835809350013733f, 0.0031378346029669046f, 0.0036973918322473764f, 0.00361299654468894f, 0.002483300631865859f, 0.002792157232761383f, 0.003255515592172742f, 0.0033342805691063404f, 0.003285034792497754f, 0.004850376397371292f, 0.003708690172061324f, 0.0029536173678934574f, 0.0034147838596254587f, 0.00296035036444664f, 0.0030354568734765053f, 0.003531943541020155f, 0.002568884054198861f, 0.00258187809959054f, 0.002228695899248123f, 0.0032018853817135096f, 0.003795725991949439f, 0.003680084366351366f, 0.0028976709581911564f, 0.0028962716460227966f, 0.003906558267772198f, 0.0027683654334396124f, 0.0031476945150643587f, 0.0033525305334478617f, 0.0032389401458203793f, 0.003440016647800803f, 0.0048936232924461365f, 0.0038458870258182287f, 0.0040994491428136826f, 0.003595661139115691f, 0.003270937129855156f, 0.002963389502838254f, 0.003495550947263837f, 0.003074034582823515f, 0.002959982957690954f, 0.0033636281732469797f, 0.0023453147150576115f, 0.0034456895664334297f, 0.0026171619538217783f, 0.0028219064697623253f, 0.0029659688007086515f, 0.002682575024664402f, 0.003909530583769083f, 0.0038592410273849964f, 0.0026870747096836567f, 0.0033675157465040684f, 0.003110770368948579f, 0.004069143906235695f, 0.0023861799854785204f, 0.003933181520551443f, 0.0032207726035267115f, 0.002733988221734762f, 0.0033383737318217754f, 0.002533100778236985f, 0.0034022864419966936f, 0.0036712910514324903f, 0.003329724771901965f, 0.0042627127841115f, 0.004293412435799837f, 0.0024371035397052765f);
static const ai_layer_format_type _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_i8 _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 4;
static const ai_u16 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_dilation_H_const_u16 = 4;
static const ai_size _separation_separation_1_separation_1_2_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.024785537272691727f;
static const ai_i8 _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.024785537272691727f;
static const ai_float _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.03956969082355499f;
static const ai_float _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.006282724440097809f, 0.004350249655544758f, 0.004381036851555109f, 0.004255338571965694f, 0.0032320956233888865f, 0.004849019460380077f, 0.004726053681224585f, 0.004476160742342472f, 0.005053315311670303f, 0.005430915392935276f, 0.0038737792056053877f, 0.004282815381884575f, 0.0036020793486386538f, 0.004082730505615473f, 0.003912162501364946f, 0.0037807326298207045f, 0.0040625655092298985f, 0.003701491979882121f, 0.0037977867759764194f, 0.004060256294906139f, 0.0037802141159772873f, 0.004184302408248186f, 0.004290909506380558f, 0.005230908747762442f, 0.004301622975617647f, 0.00461844215169549f, 0.004498624242842197f, 0.004405394196510315f, 0.0036710102576762438f, 0.0046469420194625854f, 0.0045038084499537945f, 0.00489426963031292f, 0.004352225922048092f, 0.003854580922052264f, 0.003802551655098796f, 0.004053095821291208f, 0.00471960986033082f, 0.004578425548970699f, 0.005237197037786245f, 0.004316151142120361f, 0.004364837892353535f, 0.004544813185930252f, 0.0037167223636060953f, 0.0036659017205238342f, 0.0038257327396422625f, 0.005205581896007061f, 0.0047918702475726604f, 0.004525586497038603f, 0.003954143729060888f, 0.004171513486653566f, 0.0037985211238265038f, 0.005351511761546135f, 0.0047305128537118435f, 0.003897125832736492f, 0.004920811392366886f, 0.004112095572054386f, 0.004820391535758972f, 0.004416530020534992f, 0.004477084614336491f, 0.004480740055441856f, 0.003930864855647087f, 0.005013438407331705f, 0.005588643252849579f, 0.003932658117264509f, 0.0045559522695839405f, 0.005077173467725515f, 0.004432118497788906f, 0.004384904634207487f, 0.004134219605475664f, 0.0036914993543177843f, 0.0035993861965835094f, 0.00518853310495615f, 0.0046664015389978886f, 0.005184291396290064f, 0.004592963494360447f, 0.004028932191431522f, 0.004349302966147661f, 0.005540515761822462f, 0.004553866107016802f, 0.004204174969345331f, 0.0034480176400393248f, 0.003225672524422407f, 0.004114700015634298f, 0.004557614214718342f, 0.003871490014716983f, 0.003576042130589485f, 0.0038368445821106434f, 0.004782578907907009f, 0.004340707324445248f, 0.005177500657737255f, 0.005380649119615555f, 0.003693570848554373f, 0.004105017054826021f, 0.004729083739221096f, 0.004163348115980625f, 0.0038159301038831472f, 0.003970001358538866f, 0.005120156332850456f, 0.0044128308072686195f, 0.004092515911906958f, 0.004336469806730747f, 0.004229935817420483f, 0.0037624433171004057f, 0.004261428490281105f, 0.004593782592564821f, 0.006735519506037235f, 0.00414389930665493f, 0.005184457637369633f, 0.004323909990489483f, 0.0037435332778841257f, 0.004214555490761995f, 0.00486714206635952f, 0.004738498479127884f, 0.004184907302260399f, 0.004617488477379084f, 0.0036068749614059925f, 0.004841816145926714f, 0.003960373345762491f, 0.006202823016792536f, 0.004345374647527933f, 0.005289415363222361f, 0.0042056553065776825f, 0.00392137048766017f, 0.00412237411364913f, 0.0035689056385308504f, 0.005223433021456003f, 0.004314154852181673f, 0.004429773893207312f);
static const ai_layer_format_type _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.07482346147298813f;
static const ai_float _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.1598939299583435f;
static const ai_float _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0024148691445589066f, 0.0029879314824938774f, 0.002808475634083152f, 0.002845029579475522f, 0.002815445652231574f, 0.0033592460677027702f, 0.0036597847938537598f, 0.0026754264254122972f, 0.0036934278905391693f, 0.0029441739898175f, 0.00341916736215353f, 0.0032474424224346876f, 0.003273542271926999f, 0.0021133655682206154f, 0.003227695357054472f, 0.002233764622360468f, 0.0027626866940408945f, 0.003611893393099308f, 0.0020808971021324396f, 0.002898372942581773f, 0.0025764440651983023f, 0.0031119948253035545f, 0.002762907650321722f, 0.0028662546537816525f, 0.002832777099683881f, 0.003003261750563979f, 0.003113522892817855f, 0.004814412910491228f, 0.003031542059034109f, 0.0034286293666809797f, 0.003072598483413458f, 0.0028666891157627106f, 0.0040696426294744015f, 0.0023673323448747396f, 0.003430209821090102f, 0.0027396404184401035f, 0.0035688825882971287f, 0.002987340558320284f, 0.003207184374332428f, 0.0029008393175899982f, 0.0029984419234097004f, 0.003094194456934929f, 0.0025313023943454027f, 0.002668862696737051f, 0.0025305396411567926f, 0.0035719342995435f, 0.0027701309882104397f, 0.002729859435930848f, 0.0032443401869386435f, 0.003730462398380041f, 0.0029747888911515474f, 0.0026459263172000647f, 0.0022902770433574915f, 0.002930783899500966f, 0.0029499121010303497f, 0.002329427981749177f, 0.0029487810097634792f, 0.004024500958621502f, 0.0030552628450095654f, 0.0024377843365073204f, 0.0045414092019200325f, 0.002962952945381403f, 0.0022688370663672686f, 0.003083289135247469f, 0.003685293486341834f, 0.0024807609152048826f, 0.002341659739613533f, 0.0025184929836541414f, 0.002661497797816992f, 0.002730197738856077f, 0.0021396097727119923f, 0.00225815805606544f, 0.002765463199466467f, 0.0025673587806522846f, 0.003472336335107684f, 0.003936295863240957f, 0.004043475724756718f, 0.0025883237831294537f, 0.0020242512691766024f, 0.002197510562837124f, 0.002993376925587654f, 0.002710056956857443f, 0.0033686403185129166f, 0.003118279157206416f, 0.00288232765160501f, 0.0035710029769688845f, 0.0029521160759031773f, 0.003830805653706193f, 0.002981181489303708f, 0.002528740093111992f, 0.003720876993611455f, 0.0035973924677819014f, 0.0034969958942383528f, 0.0026660060975700617f, 0.0026384778320789337f, 0.0033342509996145964f, 0.0024693890009075403f, 0.004557116888463497f, 0.0029868055135011673f, 0.002670428715646267f, 0.0025057850871235132f, 0.0022622093092650175f, 0.0041099186055362225f, 0.0024843260180205107f, 0.004093775060027838f, 0.004135052673518658f, 0.0036326462868601084f, 0.0032766482327133417f, 0.002940151374787092f, 0.0024283172097057104f, 0.003216330660507083f, 0.0022359960712492466f, 0.0028877814766019583f, 0.0029230460058897734f, 0.0029684898909181356f, 0.0025025028735399246f, 0.0029908085707575083f, 0.004462705459445715f, 0.00249806372448802f, 0.0035472095478326082f, 0.003409324213862419f, 0.0020547679159790277f, 0.003070962382480502f, 0.0037160352803766727f, 0.0025930111296474934f, 0.004003474954515696f, 0.0024670420680195093f, 0.003272139234468341f, 0.004058478400111198f, 0.0036396656651049852f, 0.0029588844627141953f, 0.003468906506896019f, 0.0036727197002619505f, 0.0025879701133817434f, 0.0022668230812996626f, 0.0031918995082378387f, 0.003127607051283121f, 0.0028145238757133484f, 0.0029952304903417826f, 0.0029254502151161432f, 0.0029674889519810677f, 0.003276980482041836f, 0.002299531828612089f, 0.001990735996514559f, 0.002232054015621543f, 0.002537338761612773f, 0.003794864285737276f, 0.002880919026210904f, 0.004044427070766687f, 0.003226323751732707f, 0.0026899962686002254f, 0.002670674817636609f, 0.00312588713131845f, 0.0026286705397069454f, 0.0029784017242491245f, 0.003513853531330824f, 0.0028197874780744314f, 0.002782400231808424f, 0.003363558789715171f, 0.003090477315708995f, 0.002547565847635269f, 0.0035124062560498714f, 0.0027135193813592196f, 0.002899619285017252f, 0.0030354068148881197f, 0.003365218173712492f, 0.004220253322273493f, 0.00370547897182405f, 0.0027292848099023104f, 0.0028767650946974754f, 0.002762141637504101f, 0.0021625019144266844f, 0.003976570442318916f, 0.002997705014422536f, 0.0029743299819529057f, 0.002314518904313445f, 0.002178717404603958f, 0.003549810964614153f, 0.0037893240805715322f, 0.0027836430817842484f, 0.0033855948131531477f, 0.00240715011022985f, 0.002550555858761072f, 0.0025730060879141092f, 0.003900203388184309f, 0.0028221504762768745f, 0.0031845804769545794f, 0.003213347867131233f, 0.0025523053482174873f, 0.0022082659415900707f, 0.0020847346168011427f, 0.003183263586834073f, 0.003053782507777214f, 0.003727888921275735f, 0.002001437358558178f, 0.0030255853198468685f, 0.002598714781925082f, 0.002566520357504487f, 0.004100273363292217f, 0.003976990934461355f, 0.0033982146997004747f, 0.0022690158803015947f, 0.003865503240376711f, 0.002493155188858509f, 0.0033078803680837154f, 0.0026101937983185053f, 0.003473836462944746f, 0.002876795595511794f, 0.004084914457052946f, 0.004174753092229366f, 0.00492657907307148f, 0.002788831479847431f, 0.003355820430442691f, 0.005481141619384289f, 0.0025717096868902445f, 0.0033855868969112635f, 0.004059304483234882f, 0.0023832502774894238f, 0.002963006729260087f, 0.0030556144192814827f, 0.0026715626008808613f, 0.002823683200404048f, 0.002517886459827423f, 0.001701870234683156f, 0.004343422129750252f, 0.0028339303098618984f, 0.002462618052959442f, 0.0026815314777195454f, 0.003071787767112255f, 0.002433725167065859f, 0.003034569788724184f, 0.0037041138857603073f, 0.0025072270072996616f, 0.004040135070681572f, 0.0027518754359334707f, 0.0021879603154957294f, 0.0023958415258675814f, 0.003031338332220912f, 0.003030314575880766f, 0.0030161908362060785f, 0.003905431367456913f, 0.0029560893308371305f, 0.002934735966846347f, 0.00347465043887496f, 0.002650483511388302f, 0.003256085328757763f, 0.003015493508428335f, 0.002598390681669116f, 0.0024422798305749893f, 0.002896783174946904f, 0.003040502779185772f, 0.002500477945432067f, 0.0024229607079178095f, 0.0034505545627325773f, 0.003657071152701974f, 0.0032558131497353315f);
static const ai_layer_format_type _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_i8 _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 8;
static const ai_u16 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_dilation_H_const_u16 = 8;
static const ai_size _separation_separation_1_separation_1_3_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.023087047040462494f;
static const ai_i8 _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.023087047040462494f;
static const ai_float _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.04226010665297508f;
static const ai_float _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004048002418130636f, 0.004804592113941908f, 0.004929970018565655f, 0.0036756640765815973f, 0.0036691948771476746f, 0.004678665194660425f, 0.003946004435420036f, 0.004198610316962004f, 0.003774026408791542f, 0.005053077358752489f, 0.00491164717823267f, 0.003845278173685074f, 0.004919425584375858f, 0.005206469912081957f, 0.005172001197934151f, 0.0038156118243932724f, 0.004230233374983072f, 0.0046109724789857864f, 0.0044574742205441f, 0.003891609376296401f, 0.003466229420155287f, 0.004877671133726835f, 0.003957586828619242f, 0.0055565424263477325f, 0.004317425191402435f, 0.00406563188880682f, 0.004437982104718685f, 0.005050009582191706f, 0.006271569058299065f, 0.005914794746786356f, 0.004935573320835829f, 0.004233721178025007f, 0.006646761205047369f, 0.004504568874835968f, 0.0042642345651984215f, 0.0046338667161762714f, 0.0040848879143595695f, 0.005056840367615223f, 0.004466826096177101f, 0.005091975908726454f, 0.004464311059564352f, 0.00633461307734251f, 0.003991350531578064f, 0.005268007982522249f, 0.006115941796451807f, 0.004683873616158962f, 0.005208558868616819f, 0.0035459985956549644f, 0.00560712767764926f, 0.004050243645906448f, 0.004944481886923313f, 0.0050537786446511745f, 0.004359437618404627f, 0.004213271662592888f, 0.004373278468847275f, 0.004117591306567192f, 0.003533600829541683f, 0.005338113754987717f, 0.0036593805998563766f, 0.004722882062196732f, 0.0035409925039857626f, 0.004326129797846079f, 0.004226466175168753f, 0.004190740175545216f, 0.0038714881520718336f, 0.004925897344946861f, 0.005242099054157734f, 0.004152185749262571f, 0.004261237569153309f, 0.005437801592051983f, 0.00381231470964849f, 0.0052730366587638855f, 0.004431449342519045f, 0.004294545389711857f, 0.004184476099908352f, 0.004475482739508152f, 0.004762041382491589f, 0.004099651239812374f, 0.003985555376857519f, 0.004470077343285084f, 0.0048645841889083385f, 0.005520947743207216f, 0.004961247555911541f, 0.0040046414360404015f, 0.0045773484744131565f, 0.004156185779720545f, 0.004341076593846083f, 0.0037396003026515245f, 0.005457203835248947f, 0.005075922701507807f, 0.004230808466672897f, 0.004156897310167551f, 0.005660615395754576f, 0.0047780354507267475f, 0.004595569800585508f, 0.004035415593534708f, 0.005230642389506102f, 0.00500359944999218f, 0.003768347203731537f, 0.0039053407963365316f, 0.0046139368787407875f, 0.004346578847616911f, 0.004282759968191385f, 0.004596542567014694f, 0.005625643767416477f, 0.0046681794337928295f, 0.004202751908451319f, 0.004458501935005188f, 0.004516256507486105f, 0.005120671354234219f, 0.00455008540302515f, 0.004613187164068222f, 0.004647502209991217f, 0.004996772855520248f, 0.0044296965934336185f, 0.004939704202115536f, 0.0041679018177092075f, 0.005066615995019674f, 0.004296292085200548f, 0.0040122633799910545f, 0.0045495242811739445f, 0.004206193145364523f, 0.003752474207431078f, 0.004485527519136667f, 0.0048667388036847115f, 0.004318243823945522f, 0.004904213361442089f, 0.0046139364130795f);
static const ai_layer_format_type _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.08774295449256897f;
static const ai_float _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.18767017126083374f;
static const ai_float _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0023172495421022177f, 0.0035192929208278656f, 0.0034894440323114395f, 0.0035484498366713524f, 0.003095819614827633f, 0.004007584881037474f, 0.003732574637979269f, 0.0036339005455374718f, 0.002657987643033266f, 0.004118490964174271f, 0.0019530747085809708f, 0.0021520655136555433f, 0.0020000310614705086f, 0.003921118099242449f, 0.0030610477551817894f, 0.0033510704524815083f, 0.002566675888374448f, 0.0026303415652364492f, 0.0031517683528363705f, 0.0028322378639131784f, 0.0034473957493901253f, 0.0031209413427859545f, 0.002920613856986165f, 0.0029931808821856976f, 0.0023323630448430777f, 0.0028056262526661158f, 0.0016956774052232504f, 0.0028384181205183268f, 0.001871977117843926f, 0.002903737360611558f, 0.0022996379993855953f, 0.0034500109031796455f, 0.0022809552028775215f, 0.0020561593119055033f, 0.002019510604441166f, 0.002118056872859597f, 0.0028446284122765064f, 0.002349262125790119f, 0.0027767890132963657f, 0.0030405032448470592f, 0.002552974969148636f, 0.0031353295780718327f, 0.00189489615149796f, 0.003499708604067564f, 0.00275267637334764f, 0.0036046046297997236f, 0.003545602783560753f, 0.003301252843812108f, 0.0030819964595139027f, 0.0029872108716517687f, 0.0026879170909523964f, 0.0034102185163646936f, 0.0035457948688417673f, 0.002787023549899459f, 0.002933638170361519f, 0.0025934551376849413f, 0.0025115732569247484f, 0.003563044359907508f, 0.001960522262379527f, 0.0030278400518000126f, 0.003476228564977646f, 0.0035789399407804012f, 0.0032023563981056213f, 0.002850710181519389f, 0.0036901324056088924f, 0.003737282706424594f, 0.0028051910921931267f, 0.0021749918814748526f, 0.0024220673367381096f, 0.002732505090534687f, 0.003689550794661045f, 0.00275808060541749f, 0.002873843302950263f, 0.003500894410535693f, 0.00249541737139225f, 0.002619613893330097f, 0.003086869604885578f, 0.002498013898730278f, 0.0026442345697432756f, 0.0021910606883466244f, 0.0020807371474802494f, 0.0028110542334616184f, 0.0025388882495462894f, 0.0025929610710591078f, 0.0021903368178755045f, 0.00401972746476531f, 0.0021659601479768753f, 0.0025924628134816885f, 0.0031761405989527702f, 0.00263269804418087f, 0.002502647927030921f, 0.0032762105111032724f, 0.0027601381298154593f, 0.0024506680201739073f, 0.0030860318802297115f, 0.002969538327306509f, 0.0036777507048100233f, 0.002145636361092329f, 0.0028372632805258036f, 0.0033209500834345818f, 0.004194672219455242f, 0.00326228397898376f, 0.003190886229276657f, 0.002605037298053503f, 0.003138094674795866f, 0.0036005834117531776f, 0.00241716462187469f, 0.0021778568625450134f, 0.0030641297344118357f, 0.0021209819242358208f, 0.0030590365640819073f, 0.0019715132657438517f, 0.0036739322822541f, 0.00373191200196743f, 0.0033192108385264874f, 0.0029690770898014307f, 0.0027190549299120903f, 0.0025023184716701508f, 0.00240861508063972f, 0.0029290555976331234f, 0.003416077932342887f, 0.00330765126273036f, 0.0029997089877724648f, 0.0022320717107504606f, 0.003407162381336093f, 0.0018777992809191346f, 0.0035197394900023937f, 0.0029075928032398224f, 0.003837769851088524f, 0.0030413581989705563f, 0.002813101513311267f, 0.002835050458088517f, 0.002981632249429822f, 0.002960579004138708f, 0.0035424819216132164f, 0.002526361495256424f, 0.0021278648637235165f, 0.0025986633263528347f, 0.0037093334831297398f, 0.003837276715785265f, 0.0034789417404681444f, 0.003448684699833393f, 0.0031709230970591307f, 0.0019886824302375317f, 0.0035210787318646908f, 0.0030232747085392475f, 0.002692493377253413f, 0.0037949972320348024f, 0.0035406441893428564f, 0.00270284665748477f, 0.0028483071364462376f, 0.0025074926670640707f, 0.0021195481531322002f, 0.0037716152146458626f, 0.002407100284472108f, 0.003153512952849269f, 0.00265404861420393f, 0.0027088874485343695f, 0.0032389818225055933f, 0.0030514271929860115f, 0.0026154641527682543f, 0.0026670685037970543f, 0.002038778970018029f, 0.003813127288594842f, 0.0023053300101310015f, 0.0034371016081422567f, 0.002495513530448079f, 0.0015620689373463392f, 0.00295934546738863f, 0.0030501007568091154f, 0.0037541149649769068f, 0.0021668404806405306f, 0.0032347647938877344f, 0.0034365742467343807f, 0.003512141527608037f, 0.0029861817602068186f, 0.0027649158146232367f, 0.002418198622763157f, 0.0033876739908009768f, 0.0023530840408056974f, 0.0031553858425468206f, 0.002532820450142026f, 0.003402556525543332f, 0.0031707927118986845f, 0.0023619472049176693f, 0.003050459548830986f, 0.0031569069251418114f, 0.002342422027140856f, 0.003222452010959387f, 0.003076456021517515f, 0.0026897352654486895f, 0.0029446582775563f, 0.0025905745569616556f, 0.002142592566087842f, 0.0036025175359100103f, 0.003672346705570817f, 0.002673280192539096f, 0.0026044929400086403f, 0.002083861269056797f, 0.0025322139263153076f, 0.0020248128566890955f, 0.003000097582116723f, 0.002312942175194621f, 0.003016271162778139f, 0.00269997282885015f, 0.002623887499794364f, 0.0035902962554246187f, 0.0036802568938583136f, 0.0023738567251712084f, 0.002657847013324499f, 0.002181026851758361f, 0.002807323820888996f, 0.00286142248660326f, 0.0028920983895659447f, 0.004021580331027508f, 0.0026807759422808886f, 0.002873215824365616f, 0.003000145312398672f, 0.0026416759938001633f, 0.0015099745942279696f, 0.0026404003147035837f, 0.0029394037555903196f, 0.002468107733875513f, 0.0020868207793682814f, 0.003078776178881526f, 0.0027701673097908497f, 0.003556680865585804f, 0.002358622383326292f, 0.002349636284634471f, 0.0023121151607483625f, 0.003617179347202182f, 0.0031314780935645103f, 0.002653865609318018f, 0.002755241235718131f, 0.0020484658889472485f, 0.0024473611265420914f, 0.0025911135599017143f, 0.00256114499643445f, 0.00626528263092041f, 0.002808090765029192f, 0.0028251702897250652f, 0.00245053693652153f, 0.004090482834726572f, 0.0031438134610652924f, 0.002681727521121502f, 0.0022502446081489325f, 0.003424827242270112f, 0.0026560823898762465f, 0.00272855581715703f, 0.003381252521649003f, 0.002002753084525466f, 0.0028640057425945997f, 0.003076281165704131f, 0.0028208328876644373f, 0.0034835245460271835f, 0.0026074585039168596f);
static const ai_layer_format_type _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_i8 _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 16;
static const ai_u16 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_dilation_H_const_u16 = 16;
static const ai_size _separation_separation_1_separation_1_4_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.02894188091158867f;
static const ai_i8 _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.02894188091158867f;
static const ai_float _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.0417868010699749f;
static const ai_float _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004546483047306538f, 0.005518608260899782f, 0.005914363544434309f, 0.0050803241319954395f, 0.00385162141174078f, 0.0037695146165788174f, 0.003965072333812714f, 0.004137742333114147f, 0.004996336996555328f, 0.005331612192094326f, 0.005968206562101841f, 0.0033663695212453604f, 0.004525966476649046f, 0.0046331072226166725f, 0.0037661062087863684f, 0.005071958526968956f, 0.004799117334187031f, 0.0038876773323863745f, 0.004919816739857197f, 0.0033853768836706877f, 0.003601962234824896f, 0.004553921055048704f, 0.004964027553796768f, 0.004209491889923811f, 0.0051824296824634075f, 0.005405477248132229f, 0.0049025388434529305f, 0.004637478850781918f, 0.003355514956638217f, 0.004286837764084339f, 0.00413257721811533f, 0.0036792433820664883f, 0.0034132800064980984f, 0.004137528594583273f, 0.004377955105155706f, 0.0054818023927509785f, 0.00395688833668828f, 0.0042591821402311325f, 0.004940940998494625f, 0.005209685303270817f, 0.004110400564968586f, 0.004862332250922918f, 0.005066591314971447f, 0.004560085479170084f, 0.004766632337123156f, 0.006161980330944061f, 0.004342904780060053f, 0.004386143293231726f, 0.005285425111651421f, 0.004436683841049671f, 0.004404522478580475f, 0.004408787935972214f, 0.004853906575590372f, 0.004749954678118229f, 0.00507193012163043f, 0.004391624592244625f, 0.004140114411711693f, 0.004833095241338015f, 0.003292472567409277f, 0.006006255280226469f, 0.003984853159636259f, 0.004852763842791319f, 0.004084097687155008f, 0.004488249309360981f, 0.00387418526224792f, 0.003773071337491274f, 0.004820028319954872f, 0.0038587998133152723f, 0.004711381625384092f, 0.004309428855776787f, 0.004452380817383528f, 0.004061635117977858f, 0.004247785545885563f, 0.004263139795511961f, 0.007964721880853176f, 0.0038913676980882883f, 0.004120272118598223f, 0.007140148431062698f, 0.0038747128564864397f, 0.00449999887496233f, 0.0041785105131566525f, 0.005123844835907221f, 0.004390491638332605f, 0.005511239171028137f, 0.004041821230202913f, 0.0047604176215827465f, 0.004698344971984625f, 0.003910320810973644f, 0.0037875466514378786f, 0.004601862747222185f, 0.0038518463261425495f, 0.004080369137227535f, 0.00370360747911036f, 0.004145141690969467f, 0.003729711752384901f, 0.0033233999274671078f, 0.004102743696421385f, 0.004540045280009508f, 0.0041954405605793f, 0.0054885996505618095f, 0.004338324069976807f, 0.0056288959458470345f, 0.004101271741092205f, 0.004101383499801159f, 0.004153797402977943f, 0.00426517054438591f, 0.004032200202345848f, 0.005123268347233534f, 0.003638419322669506f, 0.004877849481999874f, 0.004211631137877703f, 0.005515718832612038f, 0.00395115977153182f, 0.004985573701560497f, 0.0048520988784730434f, 0.005216607358306646f, 0.004206370562314987f, 0.0037306789308786392f, 0.004463196732103825f, 0.0039084311574697495f, 0.004356271121650934f, 0.004487167112529278f, 0.00486764358356595f, 0.0038073258474469185f, 0.005467280745506287f, 0.006742383819073439f, 0.004605364054441452f, 0.0048772660084068775f);
static const ai_layer_format_type _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.09200507402420044f;
static const ai_float _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.19895979762077332f;
static const ai_float _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0033431770280003548f, 0.0029498913791030645f, 0.004890337120741606f, 0.004753537941724062f, 0.002599922474473715f, 0.003063672687858343f, 0.003182340646162629f, 0.002607582602649927f, 0.002917669713497162f, 0.0027294603642076254f, 0.0043684346601367f, 0.0038399139884859324f, 0.0035511599853634834f, 0.003148207673802972f, 0.004182072356343269f, 0.0033219498582184315f, 0.0022552486043423414f, 0.002192420419305563f, 0.003642764175310731f, 0.0024606308434158564f, 0.002300306921824813f, 0.0021483707241714f, 0.004236198496073484f, 0.0022238988894969225f, 0.0038295334670692682f, 0.0019422717159613967f, 0.0022503009531646967f, 0.0042012156918644905f, 0.004005552269518375f, 0.002451924607157707f, 0.003329565515741706f, 0.003470219438895583f, 0.002381635131314397f, 0.002305680885910988f, 0.0026187582407146692f, 0.0025231291074305773f, 0.0025674498174339533f, 0.002518711145967245f, 0.0033138212747871876f, 0.0030094017274677753f, 0.001965816831216216f, 0.0031428541988134384f, 0.0036305896937847137f, 0.004246106371283531f, 0.002368340967223048f, 0.0021446160972118378f, 0.0021173006389290094f, 0.0025767034385353327f, 0.0015280918451026082f, 0.0020921530667692423f, 0.0025809898506850004f, 0.0033180024474859238f, 0.002046483801677823f, 0.003613764652982354f, 0.004663998261094093f, 0.0024426316376775503f, 0.002127806656062603f, 0.0025471257977187634f, 0.0024654720909893513f, 0.002646020147949457f, 0.001863911864347756f, 0.0035900073125958443f, 0.002048025606200099f, 0.0028760875575244427f, 0.0033846506848931313f, 0.003032578155398369f, 0.0021548615768551826f, 0.0028466240037232637f, 0.0024447443429380655f, 0.003775940043851733f, 0.002758211921900511f, 0.0017674091504886746f, 0.002449985360726714f, 0.003384872106835246f, 0.004337311256676912f, 0.003740269225090742f, 0.0018241441575810313f, 0.003339596791192889f, 0.0023803412914276123f, 0.003043168457224965f, 0.0038616920355707407f, 0.0026035148184746504f, 0.0025231698527932167f, 0.0031246719881892204f, 0.0025067979004234076f, 0.0028653121553361416f, 0.0028535076417028904f, 0.00226594228297472f, 0.005110932048410177f, 0.002133596921339631f, 0.002953511429950595f, 0.002807609038427472f, 0.0028403052128851414f, 0.0027770614251494408f, 0.002554992213845253f, 0.002161394339054823f, 0.0030190434772521257f, 0.003126626368612051f, 0.0028682462871074677f, 0.0029178857803344727f, 0.0023968417663127184f, 0.0018503050087019801f, 0.0021811844781041145f, 0.002746167592704296f, 0.002309829695150256f, 0.0016262283315882087f, 0.0025905421935021877f, 0.0031878226436674595f, 0.0033610896207392216f, 0.003017911221832037f, 0.0035175734665244818f, 0.0020844656974077225f, 0.0030190281104296446f, 0.0021258227061480284f, 0.0019983346574008465f, 0.0026765523944050074f, 0.002143669640645385f, 0.0028057543095201254f, 0.003771980758756399f, 0.003527113702148199f, 0.0016550549771636724f, 0.0026972293853759766f, 0.0031077938620001078f, 0.002294480102136731f, 0.0026298179291188717f, 0.001724633271805942f, 0.0023651826195418835f, 0.0023057362996041775f, 0.0035625204909592867f, 0.0024675270542502403f, 0.0029160480480641127f, 0.00259126047603786f, 0.00267646461725235f, 0.0040779272094368935f, 0.0023494677152484655f, 0.00276817474514246f, 0.0024946085177361965f, 0.003498631762340665f, 0.0020011875312775373f, 0.00194906210526824f, 0.004474969580769539f, 0.002904172521084547f, 0.0027984469197690487f, 0.0035120449028909206f, 0.0023449882864952087f, 0.0026233948301523924f, 0.0031763892620801926f, 0.0031944825313985348f, 0.0026660922449082136f, 0.002597600920125842f, 0.0031953472644090652f, 0.002587690018117428f, 0.002822702517732978f, 0.002463283482939005f, 0.0036624372005462646f, 0.002173613989725709f, 0.0025604842230677605f, 0.002848405856639147f, 0.0025388007052242756f, 0.002615167759358883f, 0.002522587776184082f, 0.0038216717075556517f, 0.0031821641605347395f, 0.0024375354405492544f, 0.0024648706894367933f, 0.0023288715165108442f, 0.0028898902237415314f, 0.002205869182944298f, 0.002615417819470167f, 0.0030009665060788393f, 0.002476497320458293f, 0.002812108490616083f, 0.0025597205385565758f, 0.004286258947104216f, 0.0021337762009352446f, 0.0029622982256114483f, 0.002260207198560238f, 0.002290307777002454f, 0.002959005068987608f, 0.002526121214032173f, 0.00289140734821558f, 0.002428995445370674f, 0.003398645669221878f, 0.0033822215627878904f, 0.0016842734767124057f, 0.002938068239018321f, 0.0027867532335221767f, 0.0026524392887949944f, 0.00244712526910007f, 0.002978769363835454f, 0.002749927807599306f, 0.0038942121900618076f, 0.0030368342995643616f, 0.002793741412460804f, 0.0025023131165653467f, 0.002767215482890606f, 0.0022321913857012987f, 0.002145641716197133f, 0.0024756193161010742f, 0.002358542289584875f, 0.0027689074631780386f, 0.0028011586982756853f, 0.0017039799131453037f, 0.003297681687399745f, 0.0026299695018678904f, 0.004475563298910856f, 0.002970850095152855f, 0.002641933271661401f, 0.0028183599933981895f, 0.003245410742238164f, 0.0032410004641860723f, 0.0031379933934658766f, 0.00362090184353292f, 0.0027450097259134054f, 0.0026311890687793493f, 0.0021312027238309383f, 0.003579946933314204f, 0.003962188493460417f, 0.003040367504581809f, 0.0026474231854081154f, 0.0026612768415361643f, 0.001902208081446588f, 0.0046638078056275845f, 0.0023124604485929012f, 0.002877325052395463f, 0.002567119663581252f, 0.0020211879163980484f, 0.002336380537599325f, 0.002589288866147399f, 0.004500336945056915f, 0.002554318867623806f, 0.0024127047508955f, 0.0036449935287237167f, 0.0026956635992974043f, 0.0022816851269453764f, 0.0036608511582016945f, 0.00250695226714015f, 0.001947304466739297f, 0.0020016778726130724f, 0.0019864439964294434f, 0.0024740532971918583f, 0.0032546843867748976f, 0.0033588693477213383f, 0.002722381614148617f, 0.0027076180558651686f, 0.001984706846997142f, 0.0030515289399772882f, 0.0018176165176555514f, 0.0027524647302925587f, 0.002135258400812745f, 0.003699706634506583f, 0.0028816780541092157f, 0.003838581731542945f, 0.002825024537742138f, 0.0027871355414390564f, 0.003027545055374503f);
static const ai_layer_format_type _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_i8 _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 32;
static const ai_u16 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_dilation_H_const_u16 = 32;
static const ai_size _separation_separation_1_separation_1_5_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.029312128201127052f;
static const ai_i8 _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.029312128201127052f;
static const ai_float _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.053416624665260315f;
static const ai_float _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.004934428259730339f, 0.003821863327175379f, 0.004607758950442076f, 0.005242444109171629f, 0.004639376420527697f, 0.004358924925327301f, 0.005518627818673849f, 0.0050678313709795475f, 0.0035540855024009943f, 0.004013792145997286f, 0.004412161651998758f, 0.004679791629314423f, 0.004175985231995583f, 0.0048869699239730835f, 0.0042272284626960754f, 0.004813431762158871f, 0.0033122594468295574f, 0.00539814867079258f, 0.004456482362002134f, 0.0038831494748592377f, 0.003945385571569204f, 0.004658123478293419f, 0.0038061002269387245f, 0.005761961918324232f, 0.004690014757215977f, 0.005175572820007801f, 0.0047739469446241856f, 0.004976225551217794f, 0.0036346791312098503f, 0.004748131148517132f, 0.004736016970127821f, 0.0037544805090874434f, 0.003887775121256709f, 0.004403145518153906f, 0.004348986316472292f, 0.004723856691271067f, 0.004861893132328987f, 0.004753027111291885f, 0.0038573460187762976f, 0.005444970913231373f, 0.004446136765182018f, 0.005879721604287624f, 0.00403267377987504f, 0.004403533414006233f, 0.004776486195623875f, 0.00532402191311121f, 0.004346706438809633f, 0.004004249349236488f, 0.0047124833799898624f, 0.004666801542043686f, 0.005062044598162174f, 0.0049223932437598705f, 0.004435574635863304f, 0.0048833126202225685f, 0.004495526198297739f, 0.004468124359846115f, 0.0043149651028215885f, 0.003988010808825493f, 0.004243014845997095f, 0.005082346498966217f, 0.004844496492296457f, 0.005585332401096821f, 0.0047620125114917755f, 0.0038778523448854685f, 0.005305517464876175f, 0.004179536830633879f, 0.004427358508110046f, 0.004680559039115906f, 0.006971779279410839f, 0.00551513722166419f, 0.0041393134742975235f, 0.005232814233750105f, 0.005273965187370777f, 0.00577789731323719f, 0.005238004494458437f, 0.003840621327981353f, 0.004622301552444696f, 0.005344388075172901f, 0.004185269586741924f, 0.004318295978009701f, 0.0057067787274718285f, 0.0059130312874913216f, 0.005563803482800722f, 0.004683321807533503f, 0.004862766247242689f, 0.005778678227216005f, 0.005295510869473219f, 0.0042460584081709385f, 0.0037715299986302853f, 0.004119302611798048f, 0.004054882097989321f, 0.004555707331746817f, 0.005373955704271793f, 0.003861724166199565f, 0.004700392950326204f, 0.003911428153514862f, 0.004078857135027647f, 0.004250847268849611f, 0.0049892570823431015f, 0.004701082594692707f, 0.004168383311480284f, 0.004894350189715624f, 0.004172775894403458f, 0.004809596110135317f, 0.0040146769024431705f, 0.004728653468191624f, 0.004707717802375555f, 0.005490252282470465f, 0.0039973570965230465f, 0.006422697100788355f, 0.004731147084385157f, 0.004744371864944696f, 0.005976660642772913f, 0.004637932870537043f, 0.004512028302997351f, 0.004298413638025522f, 0.00446309382095933f, 0.0035519988741725683f, 0.004187813960015774f, 0.004073829390108585f, 0.004483960568904877f, 0.0038394692819565535f, 0.0036621151957660913f, 0.0043903375044465065f, 0.004965724423527718f, 0.005060207564383745f, 0.00456978240981698f, 0.004543503746390343f);
static const ai_layer_format_type _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.1002764105796814f;
static const ai_float _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.22480402886867523f;
static const ai_float _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.002945203799754381f, 0.0023506521247327328f, 0.0028029619716107845f, 0.0019737400580197573f, 0.0031494549475610256f, 0.0020399456843733788f, 0.0033222243655472994f, 0.0027616445440799f, 0.0018580724718049169f, 0.002461620606482029f, 0.0026422797236591578f, 0.002219119109213352f, 0.0029808511026203632f, 0.0024335035122931004f, 0.003088075667619705f, 0.002679334254935384f, 0.002121624303981662f, 0.0029652235098183155f, 0.0018710694275796413f, 0.003651996608823538f, 0.002814158098772168f, 0.0034628051798790693f, 0.0020087549928575754f, 0.0017355139134451747f, 0.0035327512305229902f, 0.003201837185770273f, 0.0026352473068982363f, 0.0021747478749603033f, 0.0038772784173488617f, 0.004582840483635664f, 0.0021763958502560854f, 0.002178891096264124f, 0.002971627051010728f, 0.00287251896224916f, 0.002301905769854784f, 0.002568045863881707f, 0.0025686239823698997f, 0.0018255399772897363f, 0.002520398935303092f, 0.00245239888317883f, 0.0023677872959524393f, 0.0026981825940310955f, 0.0017129123443737626f, 0.0019074995070695877f, 0.0025811318773776293f, 0.002233704552054405f, 0.0029723551124334335f, 0.0020645528566092253f, 0.0050702448934316635f, 0.0027190535329282284f, 0.0033131809905171394f, 0.002809051889926195f, 0.003139581996947527f, 0.003000147407874465f, 0.003030508290976286f, 0.0026097698137164116f, 0.002258752239868045f, 0.0026888567954301834f, 0.003311906708404422f, 0.003028503153473139f, 0.002732805674895644f, 0.002904376946389675f, 0.0019928892143070698f, 0.0026658261194825172f, 0.002729312051087618f, 0.002562174806371331f, 0.002828080439940095f, 0.0028151883743703365f, 0.002105351071804762f, 0.002523547038435936f, 0.0021156782750040293f, 0.0020514114294201136f, 0.0020237856078892946f, 0.0019357796991243958f, 0.0026004344690591097f, 0.0026457461062818766f, 0.002299986081197858f, 0.0028536911122500896f, 0.0033017846290022135f, 0.00309886340983212f, 0.002239591907709837f, 0.00286232796497643f, 0.0039457217790186405f, 0.002292896853759885f, 0.0020696523133665323f, 0.003430374898016453f, 0.002582365879788995f, 0.0022886088117957115f, 0.0020737561862915754f, 0.0036472284700721502f, 0.002440595766529441f, 0.0033735637553036213f, 0.002359237289056182f, 0.002711683977395296f, 0.002107168547809124f, 0.002995267743244767f, 0.0018934106919914484f, 0.0023618494160473347f, 0.0037399439606815577f, 0.0025171195156872272f, 0.0026258528232574463f, 0.004128891043365002f, 0.003315944457426667f, 0.003108573378995061f, 0.004032840486615896f, 0.003353552892804146f, 0.0032913091126829386f, 0.0017200481379404664f, 0.002701085526496172f, 0.0028997051995247602f, 0.003162640379741788f, 0.0017836785409599543f, 0.00235498184338212f, 0.002128028078004718f, 0.0022818504367023706f, 0.0024315721821039915f, 0.005267083179205656f, 0.0021344684064388275f, 0.0021048125345259905f, 0.00223210989497602f, 0.0029625489842146635f, 0.0033232111018151045f, 0.0031263462733477354f, 0.0017057210206985474f, 0.0014636341948062181f, 0.0022691020276397467f, 0.0016148010035976768f, 0.002542252419516444f, 0.0027131130918860435f, 0.0024979631416499615f, 0.0021183835342526436f, 0.0027807482983917f, 0.0023809121921658516f, 0.0022042037453502417f, 0.004618056118488312f, 0.0030168506782501936f, 0.003398645669221878f, 0.0023838155902922153f, 0.0043377988040447235f, 0.003319783601909876f, 0.0023258542641997337f, 0.0026389772538095713f, 0.001568332314491272f, 0.002414738992229104f, 0.0024000955745577812f, 0.0022051117848604918f, 0.0030058857519179583f, 0.0029941140674054623f, 0.0022697225213050842f, 0.002318380866199732f, 0.0030000987462699413f, 0.0030348075088113546f, 0.0017371829599142075f, 0.0032338984310626984f, 0.0019822088070213795f, 0.003146202303469181f, 0.0017510120524093509f, 0.001969600096344948f, 0.0026427442207932472f, 0.003270111046731472f, 0.0018337457440793514f, 0.0025964626111090183f, 0.001997769810259342f, 0.0015932157402858138f, 0.00267590768635273f, 0.0024291318841278553f, 0.0024736023042351007f, 0.0030275597237050533f, 0.002232280792668462f, 0.0016951441066339612f, 0.003249051980674267f, 0.0017031560419127345f, 0.0025044234935194254f, 0.0027961144223809242f, 0.002888999879360199f, 0.002154530491679907f, 0.001786481705494225f, 0.0018501251470297575f, 0.003215671516954899f, 0.0028142419178038836f, 0.002882963279262185f, 0.002432716079056263f, 0.0016150807496160269f, 0.0020841958466917276f, 0.0020015656482428312f, 0.002660184632986784f, 0.0022001478355377913f, 0.002853274578228593f, 0.0017432444728910923f, 0.004495464265346527f, 0.0020815900061279535f, 0.0029090309981256723f, 0.0023883399553596973f, 0.002712066052481532f, 0.002680385485291481f, 0.0023269369266927242f, 0.003654085798189044f, 0.003465249901637435f, 0.0031535273883491755f, 0.0032080821692943573f, 0.002854506252333522f, 0.0031065589282661676f, 0.0020568298641592264f, 0.0032235810067504644f, 0.0031440912280231714f, 0.0032288844231516123f, 0.001730509800836444f, 0.0021578927990049124f, 0.002476577879860997f, 0.002857363084331155f, 0.003347371704876423f, 0.0030200667679309845f, 0.0025784866884350777f, 0.0033941445872187614f, 0.0026814951561391354f, 0.0026358317118138075f, 0.0026237869169563055f, 0.002180420560762286f, 0.002452540211379528f, 0.0017105949809774756f, 0.0031623360700905323f, 0.002400539815425873f, 0.002983878133818507f, 0.0031097878236323595f, 0.0030413067433983088f, 0.0019177738577127457f, 0.002723605604842305f, 0.002589295618236065f, 0.0027763214893639088f, 0.0020428018178790808f, 0.0014996420359238982f, 0.003418193431571126f, 0.002229131292551756f, 0.002287723356857896f, 0.0019236275693401694f, 0.0020707992371171713f, 0.002836281666532159f, 0.0031004901975393295f, 0.0031829013023525476f, 0.004085115622729063f, 0.0028157043270766735f, 0.0020064704585820436f, 0.0036515912506729364f, 0.00200984301045537f, 0.0034544686786830425f, 0.002728861989453435f, 0.0033207740634679794f, 0.0031428830698132515f, 0.0021138344891369343f, 0.0020064986310899258f, 0.0025777306873351336f, 0.0021851053461432457f, 0.0013271577190607786f, 0.0025054856669157743f, 0.0024788998998701572f, 0.002854157704859972f);
static const ai_layer_format_type _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.04724409431219101f;
static const ai_i8 _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32 = 256;
static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_shape_h_const_u32 = 499;
static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32 = 1;
static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32 = 3;
static const ai_i32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_pad_W_0_const_s32 = 0;
static const ai_i32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_pad_H_0_const_s32 = 64;
static const ai_u16 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_dilation_W_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_dilation_H_const_u16 = 64;
static const ai_size _separation_separation_1_separation_1_6_dwconv_Conv_output_0_v_n_groups_const_size = 256;

static const ai_u32 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32 = 0.03317796811461449f;
static const ai_i8 _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8 = 0;

static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16 = 256;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16 = 128;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.03317796811461449f;
static const ai_float _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.06699405610561371f;
static const ai_float _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.009069319814443588f, 0.004867991432547569f, 0.00571016501635313f, 0.0049060615710914135f, 0.00542708532884717f, 0.00712537718936801f, 0.0051163313910365105f, 0.004178948234766722f, 0.004704977385699749f, 0.004177253693342209f, 0.005932118743658066f, 0.0051416875794529915f, 0.006283679977059364f, 0.005388365127146244f, 0.005564545281231403f, 0.006426297128200531f, 0.0038154113572090864f, 0.004764200188219547f, 0.0060240901075303555f, 0.005676046013832092f, 0.0032876546029001474f, 0.005707059986889362f, 0.00528367143124342f, 0.005884219892323017f, 0.004980357363820076f, 0.005698586348444223f, 0.0065273805521428585f, 0.006125922314822674f, 0.005444976035505533f, 0.004365431144833565f, 0.005123000591993332f, 0.00449586333706975f, 0.0042606922797858715f, 0.006063035223633051f, 0.004745527636259794f, 0.006539047230035067f, 0.004867475014179945f, 0.006964476313441992f, 0.006235910579562187f, 0.004563432186841965f, 0.004756505601108074f, 0.006511909421533346f, 0.006630216725170612f, 0.005883983802050352f, 0.006979811936616898f, 0.006175025831907988f, 0.004408311564475298f, 0.005539254751056433f, 0.005547136999666691f, 0.00579984113574028f, 0.004271018784493208f, 0.005426132585853338f, 0.005348081700503826f, 0.007884026505053043f, 0.00580732524394989f, 0.004562180954962969f, 0.004472984466701746f, 0.004032717552036047f, 0.006401886697858572f, 0.004871262237429619f, 0.00565716065466404f, 0.005030923057347536f, 0.0036866930313408375f, 0.005321139469742775f, 0.0045080347917973995f, 0.00460305018350482f, 0.00835336558520794f, 0.005086143035441637f, 0.005123088136315346f, 0.005953042767941952f, 0.004732527304440737f, 0.004293126054108143f, 0.006669257301837206f, 0.006099841557443142f, 0.006104015279561281f, 0.008425154723227024f, 0.0039323484525084496f, 0.004979977384209633f, 0.003682037116959691f, 0.004121279343962669f, 0.006838308181613684f, 0.004929244052618742f, 0.004815713502466679f, 0.0055976384319365025f, 0.004068206530064344f, 0.006075958721339703f, 0.005611624103039503f, 0.006435105111449957f, 0.00561421737074852f, 0.0034291089978069067f, 0.006366568151861429f, 0.0066703809425234795f, 0.004205712117254734f, 0.0037581976503133774f, 0.004527336917817593f, 0.0049933772534132f, 0.004195873625576496f, 0.005501674488186836f, 0.006037649232894182f, 0.004550850950181484f, 0.005581628065556288f, 0.00616027507930994f, 0.004506981000304222f, 0.00520461006090045f, 0.003803629195317626f, 0.004336141049861908f, 0.00466073676943779f, 0.003583562560379505f, 0.006407356355339289f, 0.006096287164837122f, 0.0088806776329875f, 0.007510167546570301f, 0.004434496629983187f, 0.005125570576637983f, 0.006544510833919048f, 0.004884005058556795f, 0.005921475123614073f, 0.0058556292206048965f, 0.004850307013839483f, 0.005700678564608097f, 0.007622223347425461f, 0.007197999861091375f, 0.004944546148180962f, 0.006678367964923382f, 0.004071357659995556f, 0.004832881037145853f, 0.004200202878564596f, 0.005108078941702843f);
static const ai_layer_format_type _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u16 _gen_masks_Conv_output_0_t_in_0_shape_w_const_u16 = 1;
static const ai_u16 _gen_masks_Conv_output_0_t_in_0_shape_h_const_u16 = 499;
static const ai_u16 _gen_masks_Conv_output_0_t_in_0_shape_ch_const_u16 = 128;
static const ai_u16 _gen_masks_Conv_output_0_t_out_0_shape_ch_const_u16 = 512;
static const ai_u16 _gen_masks_Conv_output_0_t_weight_0_shape_w_const_u16 = 1;
static const ai_u16 _gen_masks_Conv_output_0_t_weight_0_shape_h_const_u16 = 1;
static const ai_u16 _gen_masks_Conv_output_0_l_stride_1_const_u16 = 1;
static const ai_u16 _gen_masks_Conv_output_0_l_stride_0_const_u16 = 1;
static const ai_i8 _gen_masks_Conv_output_0_t_in_0_fmt_zero_const_s8 = 0;
static const ai_i8 _gen_masks_Conv_output_0_t_out_0_fmt_zero_const_s8 = 0;
static const ai_float _gen_masks_Conv_output_0_t_in_0_fmt_scale_const_f32 = 0.10796952992677689f;
static const ai_float _gen_masks_Conv_output_0_t_out_0_fmt_scale_const_f32 = 0.23050397634506226f;
static const ai_float _gen_masks_Conv_output_0_t_weight_0_fmt_scale_const_f32[] = LITE_ARRAY_VALUES(0.0025220378302037716f, 0.0014775474555790424f, 0.0013566435081884265f, 0.0012759615201503038f, 0.002699183765798807f, 0.003323816694319248f, 0.0018581905169412494f, 0.0023345716763287783f, 0.0015919646248221397f, 0.001894338522106409f, 0.0018478838028386235f, 0.0006019461434334517f, 0.0019184782868251204f, 0.0016296698013320565f, 0.001961248926818371f, 0.002100256970152259f, 0.002798485802486539f, 0.00212191604077816f, 0.0026271233800798655f, 0.0021058551501482725f, 0.0019975826144218445f, 0.0016130042495205998f, 0.001235035015270114f, 0.0010261980351060629f, 0.002685820683836937f, 0.002084227977320552f, 0.0019945839885622263f, 0.0014090422773733735f, 0.0023655721452087164f, 0.0025468303356319666f, 0.0014056129148229957f, 0.0016892552375793457f, 0.001131691737100482f, 0.0021532520186156034f, 0.002050560899078846f, 0.0012937583960592747f, 0.001839276752434671f, 0.0015655631432309747f, 0.0026925900019705296f, 0.0012169642141088843f, 0.0012320367386564612f, 0.0020186062902212143f, 0.0015934883849695325f, 0.003026776947081089f, 0.001232420327141881f, 0.002556320047006011f, 0.002362291794270277f, 0.0017514514038339257f, 0.002209677826613188f, 0.0015069106593728065f, 0.003825150430202484f, 0.0012478874996304512f, 0.0011400488438084722f, 0.0016328605124726892f, 0.001667613280005753f, 0.0016595427878201008f, 0.003247573273256421f, 0.0015436825342476368f, 0.0019906735979020596f, 0.00214717211201787f, 0.0024983123876154423f, 0.0015965760685503483f, 0.001744008157402277f, 0.0018751961179077625f, 0.0016813697293400764f, 0.002312746597453952f, 0.001638394664041698f, 0.00136899936478585f, 0.0018767007859423757f, 0.0014872276224195957f, 0.0020096206571906805f, 0.002092154463753104f, 0.0023219839204102755f, 0.0032761041074991226f, 0.0024816482327878475f, 0.0015747504075989127f, 0.0013766400516033173f, 0.0026336521841585636f, 0.0014839645009487867f, 0.0013652482302859426f, 0.0027731270529329777f, 0.0018086039926856756f, 0.0013327162014320493f, 0.0012689532013610005f, 0.0015010471688583493f, 0.0021848108153790236f, 0.0017505526775494218f, 0.0020619372371584177f, 0.002021441236138344f, 0.0013793271500617266f, 0.0022670216858386993f, 0.0020165364257991314f, 0.0014292793348431587f, 0.002346339402720332f, 0.0015736701898276806f, 0.0021624057553708553f, 0.001960136229172349f, 0.0012475643306970596f, 0.0025354025419801474f, 0.001896988251246512f, 0.0015482037561014295f, 0.0019398984732106328f, 0.001956496387720108f, 0.0015854421071708202f, 0.0026937404181808233f, 0.001905720098875463f, 0.002616692567244172f, 0.0016495276940986514f, 0.0018647428369149566f, 0.0013292522635310888f, 0.0018274917965754867f, 0.002507475670427084f, 0.0019081401405856013f, 0.0016049998812377453f, 0.0018802916165441275f, 0.0012711405288428068f, 0.0015921412268653512f, 0.0023805578239262104f, 0.0019581406377255917f, 0.002307999413460493f, 0.0008955792291089892f, 0.0019691968336701393f, 0.0020629572682082653f, 0.002284867921844125f, 0.0020889693405479193f, 0.002218768931925297f, 0.0011324238730594516f, 0.0011359353084117174f, 0.003911360166966915f, 0.0017371374415233731f, 0.0017608036287128925f, 0.0024681943468749523f, 0.0024581816978752613f, 0.0011889474699273705f, 0.0011414162581786513f, 0.0017531021730974317f, 0.0020721284672617912f, 0.001622126903384924f, 0.001427575945854187f, 0.002078657504171133f, 0.002242246177047491f, 0.0025758161209523678f, 0.002060904633253813f, 0.00144379201810807f, 0.0016827506478875875f, 0.001600109739229083f, 0.0020566682796925306f, 0.0024672658182680607f, 0.0025432901456952095f, 0.0022525889798998833f, 0.00193490379024297f, 0.001951349782757461f, 0.0021949387155473232f, 0.0014069924363866448f, 0.002653367817401886f, 0.0018711108714342117f, 0.001622912590391934f, 0.0009490018710494041f, 0.0015427201287820935f, 0.002995886607095599f, 0.002173429587855935f, 0.0010140904923900962f, 0.0015243464149534702f, 0.0023766469676047564f, 0.0009160347399301827f, 0.0018004074227064848f, 0.0024396623484790325f, 0.0021588762756437063f, 0.002677775453776121f, 0.002742222510278225f, 0.0028827546630054712f, 0.0016183847328647971f, 0.0021499686408787966f, 0.0020464714616537094f, 0.005004155915230513f, 0.0018176701851189137f, 0.0027532593812793493f, 0.0021116940770298243f, 0.001441117376089096f, 0.0015413571381941438f, 0.003647878300398588f, 0.002397352596744895f, 0.001438550534658134f, 0.0011742120841518044f, 0.001119717606343329f, 0.00267953984439373f, 0.0015601989580318332f, 0.0012939402367919683f, 0.0020016964990645647f, 0.0011700316099449992f, 0.0020161508582532406f, 0.0030107295606285334f, 0.002220784081146121f, 0.001872608088888228f, 0.002419064985588193f, 0.0016599517548456788f, 0.0015648450935259461f, 0.0018667994299903512f, 0.002167076338082552f, 0.0028039482422173023f, 0.0017731449333950877f, 0.0028022844344377518f, 0.0026754364371299744f, 0.002271413104608655f, 0.001642312970943749f, 0.002135571325197816f, 0.002690074034035206f, 0.001727783353999257f, 0.001846121158450842f, 0.0015153285348787904f, 0.0018846101593226194f, 0.002203709678724408f, 0.002171511761844158f, 0.0018659729976207018f, 0.0017372180009260774f, 0.0013167853467166424f, 0.0020399736240506172f, 0.002718583447858691f, 0.002142984652891755f, 0.0016661171102896333f, 0.0018293103203177452f, 0.0010197421070188284f, 0.0017871805466711521f, 0.0015707003185525537f, 0.0012135589495301247f, 0.0017461336683481932f, 0.0019197397632524371f, 0.0017973887734115124f, 0.003719954052940011f, 0.0015477716224268079f, 0.001333171734586358f, 0.0013169709127396345f, 0.004122007172554731f, 0.0026183973532170057f, 0.0011855150805786252f, 0.0010412050178274512f, 0.0018313083564862609f, 0.0015757032670080662f, 0.0018320081289857626f, 0.0014608612982556224f, 0.0022626265417784452f, 0.0015158437890931964f, 0.0016482988139614463f, 0.001397054991684854f, 0.002001294167712331f, 0.0028985408134758472f, 0.0024115508422255516f, 0.0013296244433149695f, 0.002530433004721999f, 0.0015357681550085545f, 0.001418938860297203f, 0.0009582064230926335f, 0.001983718480914831f, 0.0025068980176001787f, 0.002086966298520565f, 0.001736679463647306f, 0.0023661961313337088f, 0.00232299929484725f, 0.0017117294482886791f, 0.003484111512079835f, 0.0028044467326253653f, 0.0025690370239317417f, 0.001698187435977161f, 0.002787053119391203f, 0.0014664322370663285f, 0.001447141170501709f, 0.001670621451921761f, 0.0006563205388374627f, 0.001260693883523345f, 0.0017083452548831701f, 0.0017513097263872623f, 0.0011804646346718073f, 0.0021753350738435984f, 0.0024983412586152554f, 0.0013495407765731215f, 0.0018945472547784448f, 0.002017201855778694f, 0.001399824395775795f, 0.0013244355795904994f, 0.0008781429496593773f, 0.0022329718340188265f, 0.001982941059395671f, 0.0018173319986090064f, 0.001483093830756843f, 0.0016281174030154943f, 0.0028457536827772856f, 0.0015642157522961497f, 0.0023239278234541416f, 0.0012602596543729305f, 0.003039916278794408f, 0.0019067268585786223f, 0.0012410662602633238f, 0.00127304601483047f, 0.0013255702797323465f, 0.003450388554483652f, 0.0010974224423989654f, 0.0020237616263329983f, 0.0030181691981852055f, 0.001258828560821712f, 0.003507614368572831f, 0.002166737336665392f, 0.0019272411009296775f, 0.0030142238829284906f, 0.0014178338460624218f, 0.002002878114581108f, 0.0013261052081361413f, 0.0018828707979992032f, 0.0010634451173245907f, 0.0013654781505465508f, 0.0029693134129047394f, 0.002075445605441928f, 0.0015241599176079035f, 0.001039482420310378f, 0.0013846057699993253f, 0.0021700451616197824f, 0.002111321547999978f, 0.0020923956762999296f, 0.0016314598033204675f, 0.0026144389994442463f, 0.0017640331061556935f, 0.0012467452324926853f, 0.0025422845501452684f, 0.0015975377755239606f, 0.0016437422018498182f, 0.0019067503744736314f, 0.003202097723260522f, 0.0019604824483394623f, 0.0011833446333184838f, 0.002547084353864193f, 0.003378762863576412f, 0.0011788029223680496f, 0.0017228552605956793f, 0.0021882192231714725f, 0.0023755673319101334f, 0.0018606873927637935f, 0.002679184777662158f, 0.0024209788534790277f, 0.002547163749113679f, 0.0013643235433846712f, 0.0016261599957942963f, 0.002006569877266884f, 0.0019905208609998226f, 0.0019290344789624214f, 0.0011723771458491683f, 0.0030506851617246866f, 0.0032566834706813097f, 0.002719475654885173f, 0.0021951727103441954f, 0.0022732701618224382f, 0.003511156653985381f, 0.00104584323707968f, 0.0014920717803761363f, 0.002258689608424902f, 0.001726394286379218f, 0.004399372264742851f, 0.0018526565982028842f, 0.0016210856847465038f, 0.0030632251873612404f, 0.0017032528994604945f, 0.00210580718703568f, 0.0026269115041941404f, 0.0011234186822548509f, 0.0023306848015636206f, 0.005145973060280085f, 0.0022882947232574224f, 0.0012072852114215493f, 0.0016165896086022258f, 0.0015815297374501824f, 0.002095975913107395f, 0.0020110837649554014f, 0.0024615759029984474f, 0.0013287062756717205f, 0.001722441054880619f, 0.0020969293545931578f, 0.002235997235402465f, 0.0026284437626600266f, 0.0016997153870761395f, 0.0022131542209535837f, 0.0016462226631119847f, 0.0019630049355328083f, 0.0020415533799678087f, 0.002270814962685108f, 0.0013536439510062337f, 0.0013582055689767003f, 0.0025207705330103636f, 0.00204126862809062f, 0.0016710321651771665f, 0.002367306500673294f, 0.002209798200055957f, 0.0017885143170133233f, 0.0013413979904726148f, 0.0018397480016574264f, 0.002005654154345393f, 0.0014367641415446997f, 0.0014148864429444075f, 0.0022440841421484947f, 0.0018744547851383686f, 0.0015595832373946905f, 0.0013715598033741117f, 0.0015091511886566877f, 0.0014474017079919577f, 0.0015715730842202902f, 0.002588772913441062f, 0.0014742426574230194f, 0.004323096480220556f, 0.0023782674688845873f, 0.002190503990277648f, 0.0017007524147629738f, 0.002641114639118314f, 0.0010837800800800323f, 0.0029353671707212925f, 0.002307629445567727f, 0.0013500461354851723f, 0.001968943979591131f, 0.0013953795423731208f, 0.0010798202129080892f, 0.002157188020646572f, 0.0016187060391530395f, 0.0016392185352742672f, 0.0022576958872377872f, 0.0017209897050634027f, 0.0024689072743058205f, 0.002314394572749734f, 0.001261369907297194f, 0.002718107309192419f, 0.002787805162370205f, 0.002753207227215171f, 0.0013402984477579594f, 0.0010954609606415033f, 0.002280319342389703f, 0.0012395702069625258f, 0.00163669150788337f, 0.0023036422207951546f, 0.002049240516498685f, 0.0012397366808727384f, 0.00110967259388417f, 0.002282513538375497f, 0.0018295776098966599f, 0.0010732163209468126f, 0.002206833567470312f, 0.000908458314370364f, 0.0020587139297276735f, 0.0027147079817950726f, 0.0011747507378458977f, 0.001660131849348545f, 0.0016072375001385808f, 0.0019059445476159453f, 0.003294598776847124f, 0.001990149263292551f, 0.0026621005963534117f, 0.002028729533776641f, 0.0014723740750923753f, 0.0016931052086874843f, 0.001857177121564746f, 0.002075208118185401f, 0.0031297917012125254f, 0.0016054105944931507f, 0.001201271079480648f, 0.0015239566564559937f, 0.0016409304225817323f, 0.0014026889111846685f, 0.001643021940253675f, 0.0020688774529844522f, 0.002204028656706214f, 0.0023195655085146427f, 0.0016232281923294067f, 0.0021343440748751163f, 0.0023668967187404633f, 0.002330504357814789f, 0.002314757090061903f, 0.0012352147605270147f, 0.0019402614561840892f, 0.0019385238410905004f, 0.0030424464493989944f, 0.0019064684165641665f, 0.0015907383058220148f, 0.0016022404888644814f, 0.0013956387992948294f, 0.0011207695351913571f, 0.0011494498467072845f, 0.0014547795290127397f, 0.0013683302095159888f, 0.0027595949359238148f, 0.0023127542808651924f, 0.001868643332272768f, 0.0015653817681595683f, 0.0019042899366468191f, 0.0011259812163189054f, 0.0023555445950478315f, 0.002941322047263384f, 0.00220705708488822f, 0.0013004179345443845f, 0.0015424623852595687f, 0.0016995772020891309f, 0.000806509458925575f, 0.0027561543975025415f, 0.0010576554341241717f, 0.002395814750343561f, 0.0017233232501894236f, 0.0026464967522770166f, 0.0022731430362910032f, 0.002083292230963707f, 0.002371988957747817f, 0.0016350321238860488f, 0.0013419155729934573f, 0.0010632651392370462f, 0.0014720587059855461f, 0.001521690865047276f, 0.0018594381399452686f, 0.001340535469353199f, 0.002766312099993229f, 0.0018686921102926135f);
static const ai_layer_format_type _gen_masks_Conv_output_0_l_out_ch_format_const_layer_format_type = AI_LAYER_FORMAT_CHANNEL_LAST_VALID;
static const ai_u16 _gen_masks_Conv_output_0_t_out_0_shape_w_const_u16 = 1;
static const ai_u16 _gen_masks_Conv_output_0_t_out_0_shape_h_const_u16 = 499;


static const ai_u32 _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.23050397634506226f;
static const ai_i8 _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_i32 _activation_1_Sigmoid_output_0_t_in_0_shape_ch_h_prod_const_s32 = 127744;


static const ai_u32 _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_scale_const_f32 = 0.004266226664185524f;
static const ai_i8 _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_zero_const_s8 = 0;




static const ai_u32 _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_in_0_fmt_scale_const_f32 = 0.23050397634506226f;
static const ai_i8 _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_in_0_fmt_zero_const_s8 = 0;

static const ai_i32 _activation_Sigmoid_output_0_t_in_0_shape_ch_h_prod_const_s32 = 127744;


static const ai_u32 _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32 = 127744;
static const ai_float _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_scale_const_f32 = 0.0056927744299173355f;
static const ai_i8 _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_zero_const_s8 = 0;


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_run(
  stai_network* network,
  const stai_run_mode mode)
{
   STAI_UNUSED(mode)
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_ACTIVATIONS) != STAI_FLAG_ACTIVATIONS,
        STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_PTR, net_ctx->_return_code)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_INPUTS) != STAI_FLAG_INPUTS,
                  STAI_ERROR_NETWORK_INVALID_IN_PTR, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_OUTPUTS) != STAI_FLAG_OUTPUTS,
                  STAI_ERROR_NETWORK_INVALID_OUT_PTR, net_ctx->_return_code)

  _STAI_SET_ERROR(net_ctx, (net_ctx->_flags & STAI_FLAG_WEIGHTS) != STAI_FLAG_WEIGHTS,
                  STAI_ERROR_NETWORK_INVALID_WEIGHTS_PTR, net_ctx->_return_code)


  /* LITE_KERNEL_SECTION BEGIN _encoder_Conv_output_0 */
  {
      const ai_i8* _encoder_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_inputs[0] + 0);
    const ai_i8* _encoder_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 0);
    const ai_i32* _encoder_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 4096);
    ai_i8* _encoder_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_i16* _encoder_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1602720);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(95, 1, {(stai_ptr) _encoder_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_sssa8_ch(_encoder_Conv_output_0_t_in_0_ptr_const_s8, _encoder_Conv_output_0_t_in_0_shape_w_const_u16, _encoder_Conv_output_0_t_in_0_shape_h_const_u16, _encoder_Conv_output_0_t_in_0_shape_ch_const_u16, _encoder_Conv_output_0_t_weight_0_ptr_const_s8, _encoder_Conv_output_0_t_out_0_shape_ch_const_u16, _encoder_Conv_output_0_t_weight_0_shape_w_const_u16, _encoder_Conv_output_0_t_weight_0_shape_h_const_u16, _encoder_Conv_output_0_l_stride_1_const_u16, _encoder_Conv_output_0_l_stride_0_const_u16, _encoder_Conv_output_0_l_pad_W_0_const_s32, _encoder_Conv_output_0_l_pad_H_0_const_s32, _encoder_Conv_output_0_t_weight_1_ptr_const_s32, _encoder_Conv_output_0_t_in_0_fmt_zero_const_s8, _encoder_Conv_output_0_t_out_0_fmt_zero_const_s8, _encoder_Conv_output_0_t_in_0_fmt_scale_const_f32, _encoder_Conv_output_0_t_out_0_fmt_scale_const_f32, _encoder_Conv_output_0_t_weight_0_fmt_scale_const_f32, _encoder_Conv_output_0_l_out_ch_format_const_layer_format_type, _encoder_Conv_output_0_t_out_0_ptr_s8, _encoder_Conv_output_0_t_out_0_shape_w_const_u16, _encoder_Conv_output_0_t_out_0_shape_h_const_u16, 1, 2112, _encoder_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(95, 1, {(stai_ptr) _encoder_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _encoder_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _encoder_Conv_output_0_0_0__Mul_output_0_conversion */
  {
      const ai_i8* _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_float* _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1598720);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(95, 1, {(stai_ptr) _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_in_0_ptr_const_s8, _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_out_0_ptr_f32, _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_in_0_fmt_scale_const_f32, _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(95, 1, {(stai_ptr) _encoder_Conv_output_0_0_0__Mul_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _encoder_Conv_output_0_0_0__Mul_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _BottleN_S_Conv_output_0 */
  {
      const ai_i8* _BottleN_S_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    const ai_i8* _BottleN_S_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 5120);
    const ai_i32* _BottleN_S_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 37888);
    ai_i8* _BottleN_S_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1405056);
    ai_i16* _BottleN_S_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1468928);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(98, 1, {(stai_ptr) _BottleN_S_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_BottleN_S_Conv_output_0_t_in_0_ptr_const_s8, _BottleN_S_Conv_output_0_t_in_0_shape_w_const_u16, _BottleN_S_Conv_output_0_t_in_0_shape_h_const_u16, _BottleN_S_Conv_output_0_t_in_0_shape_ch_const_u16, _BottleN_S_Conv_output_0_t_weight_0_ptr_const_s8, _BottleN_S_Conv_output_0_t_out_0_shape_ch_const_u16, _BottleN_S_Conv_output_0_t_weight_0_shape_w_const_u16, _BottleN_S_Conv_output_0_t_weight_0_shape_h_const_u16, _BottleN_S_Conv_output_0_l_stride_1_const_u16, _BottleN_S_Conv_output_0_l_stride_0_const_u16, _BottleN_S_Conv_output_0_t_weight_1_ptr_const_s32, _BottleN_S_Conv_output_0_t_in_0_fmt_zero_const_s8, _BottleN_S_Conv_output_0_t_out_0_fmt_zero_const_s8, _BottleN_S_Conv_output_0_t_in_0_fmt_scale_const_f32, _BottleN_S_Conv_output_0_t_out_0_fmt_scale_const_f32, _BottleN_S_Conv_output_0_t_weight_0_fmt_scale_const_f32, _BottleN_S_Conv_output_0_l_out_ch_format_const_layer_format_type, _BottleN_S_Conv_output_0_t_out_0_ptr_s8, _BottleN_S_Conv_output_0_t_out_0_shape_w_const_u16, _BottleN_S_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _BottleN_S_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(98, 1, {(stai_ptr) _BottleN_S_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _BottleN_S_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_0_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1405056);
    const ai_i8* _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 38400);
    const ai_i32* _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 71168);
    ai_i8* _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_i16* _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 2109696);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(101, 1, {(stai_ptr) _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(101, 1, {(stai_ptr) _separation_separation_0_separation_0_0_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_0_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_0_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_0_separation_0_0_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_0_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_0_dwconv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    const ai_i8* _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 72192);
    const ai_i32* _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 72960);
    ai_i8* _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470208);
    ai_i16* _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 2109696);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(107, 1, {(stai_ptr) _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_dw_sssa8_ch(_separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_shape_h_const_u16, 0, 3536, _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(107, 1, {(stai_ptr) _separation_separation_0_separation_0_0_dwconv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_0_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470208);
    const ai_i8* _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 73984);
    const ai_i32* _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 106752);
    ai_i8* _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470080);
    ai_i16* _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1403008);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(110, 1, {(stai_ptr) _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(110, 1, {(stai_ptr) _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_0_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_0_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_0_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_0_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_1_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470080);
    const ai_i8* _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 107264);
    const ai_i32* _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 140032);
    ai_i8* _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1339776);
    ai_i16* _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1467520);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(116, 1, {(stai_ptr) _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(116, 1, {(stai_ptr) _separation_separation_0_separation_0_1_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_1_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_1_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_0_separation_0_1_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_1_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1339776);
    ai_float* _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 956544);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(119, 1, {(stai_ptr) _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(119, 1, {(stai_ptr) _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_1_act_Clip_output_0_0_0__separation_separation_0_separation_0_1_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_1_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 956544);
    ai_float* _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 952448);
    const ai_u8* _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 141056);
    const ai_u8* _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 144128);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(122, 1, {(stai_ptr) _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_stride_0_const_u16, 5, 1, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(122, 1, {(stai_ptr) _separation_separation_0_separation_0_1_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_1_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 952448);
    ai_i8* _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(122, 1, {(stai_ptr) _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(122, 1, {(stai_ptr) _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_1_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
    const ai_i8* _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 145152);
    const ai_i32* _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 177920);
    ai_i8* _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1082240);
    ai_i16* _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1080192);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(125, 1, {(stai_ptr) _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(125, 1, {(stai_ptr) _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_1_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_1_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_1_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_1_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_2_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
    const ai_i8* _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 178432);
    const ai_i32* _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 211200);
    ai_i8* _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1018880);
    ai_i16* _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(131, 1, {(stai_ptr) _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(131, 1, {(stai_ptr) _separation_separation_0_separation_0_2_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_2_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_2_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_0_separation_0_2_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_2_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_float* _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(134, 1, {(stai_ptr) _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(134, 1, {(stai_ptr) _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_2_act_Clip_output_0_0_0__separation_separation_0_separation_0_2_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_2_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
    ai_float* _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1081600);
    const ai_u8* _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 212224);
    const ai_u8* _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 215296);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(137, 1, {(stai_ptr) _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_stride_0_const_u16, 9, 1, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(137, 1, {(stai_ptr) _separation_separation_0_separation_0_2_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_2_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1081600);
    ai_i8* _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1081600);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(137, 1, {(stai_ptr) _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(137, 1, {(stai_ptr) _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_2_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1081600);
    const ai_i8* _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 216320);
    const ai_i32* _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 249088);
    ai_i8* _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1209344);
    ai_i16* _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(140, 1, {(stai_ptr) _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(140, 1, {(stai_ptr) _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_2_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_2_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_2_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_2_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_3_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1534848);
    const ai_i8* _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 249600);
    const ai_i32* _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 282368);
    ai_i8* _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 955008);
    ai_i16* _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(146, 1, {(stai_ptr) _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(146, 1, {(stai_ptr) _separation_separation_0_separation_0_3_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_3_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_3_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_0_separation_0_3_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_3_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1407104);
    ai_float* _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(149, 1, {(stai_ptr) _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(149, 1, {(stai_ptr) _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_3_act_Clip_output_0_0_0__separation_separation_0_separation_0_3_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_3_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
    ai_float* _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1013632);
    const ai_u8* _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 283392);
    const ai_u8* _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 286464);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(152, 1, {(stai_ptr) _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_stride_0_const_u16, 17, 1, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(152, 1, {(stai_ptr) _separation_separation_0_separation_0_3_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_3_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1013632);
    ai_i8* _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1013632);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(152, 1, {(stai_ptr) _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(152, 1, {(stai_ptr) _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_3_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1013632);
    const ai_i8* _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 287488);
    const ai_i32* _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 320256);
    ai_i8* _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1141376);
    ai_i16* _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(155, 1, {(stai_ptr) _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(155, 1, {(stai_ptr) _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_3_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_3_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_3_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_3_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_4_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
    const ai_i8* _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 320768);
    const ai_i32* _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 353536);
    ai_i8* _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1018880);
    ai_i16* _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(161, 1, {(stai_ptr) _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(161, 1, {(stai_ptr) _separation_separation_0_separation_0_4_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_4_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_4_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_0_separation_0_4_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_4_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_float* _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(164, 1, {(stai_ptr) _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(164, 1, {(stai_ptr) _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_4_act_Clip_output_0_0_0__separation_separation_0_separation_0_4_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_4_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
    ai_float* _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1069312);
    const ai_u8* _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 354560);
    const ai_u8* _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 357632);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(167, 1, {(stai_ptr) _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_stride_0_const_u16, 33, 1, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(167, 1, {(stai_ptr) _separation_separation_0_separation_0_4_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_4_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1069312);
    ai_i8* _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1069312);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(167, 1, {(stai_ptr) _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(167, 1, {(stai_ptr) _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_4_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1069312);
    const ai_i8* _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 358656);
    const ai_i32* _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 391424);
    ai_i8* _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1197056);
    ai_i16* _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(170, 1, {(stai_ptr) _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(170, 1, {(stai_ptr) _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_4_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_4_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_4_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_4_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_5_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1534848);
    const ai_i8* _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 391936);
    const ai_i32* _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 424704);
    ai_i8* _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 955008);
    ai_i16* _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(176, 1, {(stai_ptr) _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(176, 1, {(stai_ptr) _separation_separation_0_separation_0_5_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_5_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_5_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_0_separation_0_5_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_5_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1407104);
    ai_float* _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(179, 1, {(stai_ptr) _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(179, 1, {(stai_ptr) _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_5_act_Clip_output_0_0_0__separation_separation_0_separation_0_5_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_5_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
    ai_float* _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 989056);
    const ai_u8* _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 425728);
    const ai_u8* _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 428800);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(182, 1, {(stai_ptr) _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_stride_0_const_u16, 65, 1, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(182, 1, {(stai_ptr) _separation_separation_0_separation_0_5_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_5_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 989056);
    ai_i8* _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 989056);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(182, 1, {(stai_ptr) _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(182, 1, {(stai_ptr) _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_5_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 989056);
    const ai_i8* _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 429824);
    const ai_i32* _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 462592);
    ai_i8* _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1116800);
    ai_i16* _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(185, 1, {(stai_ptr) _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(185, 1, {(stai_ptr) _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_5_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_5_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_5_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_5_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_6_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
    const ai_i8* _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 463104);
    const ai_i32* _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 495872);
    ai_i8* _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1018880);
    ai_i16* _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(191, 1, {(stai_ptr) _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(191, 1, {(stai_ptr) _separation_separation_0_separation_0_6_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_6_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_6_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_0_separation_0_6_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_6_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_float* _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(194, 1, {(stai_ptr) _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(194, 1, {(stai_ptr) _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_6_act_Clip_output_0_0_0__separation_separation_0_separation_0_6_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_6_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
    ai_float* _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1020160);
    const ai_u8* _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 496896);
    const ai_u8* _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 499968);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(197, 1, {(stai_ptr) _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_stride_0_const_u16, 129, 1, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(197, 1, {(stai_ptr) _separation_separation_0_separation_0_6_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_6_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1020160);
    ai_i8* _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1020160);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(197, 1, {(stai_ptr) _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(197, 1, {(stai_ptr) _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_6_dwconv_Conv_output_0_0_0__separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1020160);
    const ai_i8* _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 500992);
    const ai_i32* _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 533760);
    ai_i8* _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1147904);
    ai_i16* _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(200, 1, {(stai_ptr) _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(200, 1, {(stai_ptr) _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_6_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_0_separation_0_6_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_0_separation_0_6_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_0_separation_0_6_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_0_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1016320);
    const ai_i8* _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 534272);
    const ai_i32* _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 567040);
    ai_i8* _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1080192);
    ai_i16* _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(206, 1, {(stai_ptr) _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(206, 1, {(stai_ptr) _separation_separation_1_separation_1_0_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_0_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_0_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_1_separation_1_0_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_0_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_0_dwconv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1207936);
    const ai_i8* _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 568064);
    const ai_i32* _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 568832);
    ai_i8* _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1080192);
    ai_i16* _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(212, 1, {(stai_ptr) _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_dw_sssa8_ch(_separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_shape_h_const_u16, 0, 3536, _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(212, 1, {(stai_ptr) _separation_separation_1_separation_1_0_dwconv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_0_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1080192);
    const ai_i8* _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 569856);
    const ai_i32* _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 602624);
    ai_i8* _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1207936);
    ai_i16* _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(215, 1, {(stai_ptr) _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(215, 1, {(stai_ptr) _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_0_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_0_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_0_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_0_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_1_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
    const ai_i8* _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 603136);
    const ai_i32* _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 635904);
    ai_i8* _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1018880);
    ai_i16* _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(221, 1, {(stai_ptr) _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(221, 1, {(stai_ptr) _separation_separation_1_separation_1_1_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_1_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_1_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_1_separation_1_1_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_1_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_float* _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(224, 1, {(stai_ptr) _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(224, 1, {(stai_ptr) _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_1_act_Clip_output_0_0_0__separation_separation_1_separation_1_1_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_1_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
    ai_float* _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1083648);
    const ai_u8* _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 636928);
    const ai_u8* _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 640000);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(227, 1, {(stai_ptr) _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_stride_0_const_u16, 5, 1, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(227, 1, {(stai_ptr) _separation_separation_1_separation_1_1_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_1_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1083648);
    ai_i8* _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1083648);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(227, 1, {(stai_ptr) _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(227, 1, {(stai_ptr) _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_1_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1083648);
    const ai_i8* _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 641024);
    const ai_i32* _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 673792);
    ai_i8* _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1018368);
    ai_i16* _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(230, 1, {(stai_ptr) _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(230, 1, {(stai_ptr) _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_1_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_1_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_1_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_1_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_2_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1534848);
    const ai_i8* _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 674304);
    const ai_i32* _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 707072);
    ai_i8* _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 955008);
    ai_i16* _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(236, 1, {(stai_ptr) _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(236, 1, {(stai_ptr) _separation_separation_1_separation_1_2_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_2_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_2_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_1_separation_1_2_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_2_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1407104);
    ai_float* _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(239, 1, {(stai_ptr) _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(239, 1, {(stai_ptr) _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_2_act_Clip_output_0_0_0__separation_separation_1_separation_1_2_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_2_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
    ai_float* _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1017728);
    const ai_u8* _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 708096);
    const ai_u8* _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 711168);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(242, 1, {(stai_ptr) _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_stride_0_const_u16, 9, 1, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(242, 1, {(stai_ptr) _separation_separation_1_separation_1_2_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_2_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1017728);
    ai_i8* _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1017728);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(242, 1, {(stai_ptr) _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(242, 1, {(stai_ptr) _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_2_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1017728);
    const ai_i8* _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 712192);
    const ai_i32* _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 744960);
    ai_i8* _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1145472);
    ai_i16* _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(245, 1, {(stai_ptr) _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(245, 1, {(stai_ptr) _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_2_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_2_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_2_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_2_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_3_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
    const ai_i8* _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 745472);
    const ai_i32* _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 778240);
    ai_i8* _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1018880);
    ai_i16* _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(251, 1, {(stai_ptr) _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(251, 1, {(stai_ptr) _separation_separation_1_separation_1_3_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_3_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_3_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_1_separation_1_3_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_3_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_float* _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(254, 1, {(stai_ptr) _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(254, 1, {(stai_ptr) _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_3_act_Clip_output_0_0_0__separation_separation_1_separation_1_3_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_3_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
    ai_float* _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1077504);
    const ai_u8* _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 779264);
    const ai_u8* _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 782336);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(257, 1, {(stai_ptr) _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_stride_0_const_u16, 17, 1, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(257, 1, {(stai_ptr) _separation_separation_1_separation_1_3_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_3_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1077504);
    ai_i8* _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1077504);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(257, 1, {(stai_ptr) _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(257, 1, {(stai_ptr) _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_3_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1077504);
    const ai_i8* _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 783360);
    const ai_i32* _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 816128);
    ai_i8* _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1205248);
    ai_i16* _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(260, 1, {(stai_ptr) _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(260, 1, {(stai_ptr) _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_3_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_3_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_3_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_3_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_4_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1534848);
    const ai_i8* _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 816640);
    const ai_i32* _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 849408);
    ai_i8* _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 955008);
    ai_i16* _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(266, 1, {(stai_ptr) _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(266, 1, {(stai_ptr) _separation_separation_1_separation_1_4_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_4_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_4_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_1_separation_1_4_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_4_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1407104);
    ai_float* _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(269, 1, {(stai_ptr) _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(269, 1, {(stai_ptr) _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_4_act_Clip_output_0_0_0__separation_separation_1_separation_1_4_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_4_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1023872);
    ai_float* _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1005440);
    const ai_u8* _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 850432);
    const ai_u8* _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 853504);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(272, 1, {(stai_ptr) _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_stride_0_const_u16, 33, 1, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(272, 1, {(stai_ptr) _separation_separation_1_separation_1_4_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_4_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1005440);
    ai_i8* _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1005440);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(272, 1, {(stai_ptr) _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(272, 1, {(stai_ptr) _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_4_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1005440);
    const ai_i8* _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 854528);
    const ai_i32* _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 887296);
    ai_i8* _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1133184);
    ai_i16* _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 952448);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(275, 1, {(stai_ptr) _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(275, 1, {(stai_ptr) _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_4_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_4_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_4_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_4_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_5_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 952448);
    const ai_i8* _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 887808);
    const ai_i32* _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 920576);
    ai_i8* _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1018880);
    ai_i16* _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(281, 1, {(stai_ptr) _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(281, 1, {(stai_ptr) _separation_separation_1_separation_1_5_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_5_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_5_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_1_separation_1_5_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_5_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_float* _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(284, 1, {(stai_ptr) _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(284, 1, {(stai_ptr) _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_5_act_Clip_output_0_0_0__separation_separation_1_separation_1_5_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_5_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1087744);
    ai_float* _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1052928);
    const ai_u8* _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 921600);
    const ai_u8* _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 924672);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(287, 1, {(stai_ptr) _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_stride_0_const_u16, 65, 1, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(287, 1, {(stai_ptr) _separation_separation_1_separation_1_5_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_5_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1052928);
    ai_i8* _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1052928);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(287, 1, {(stai_ptr) _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(287, 1, {(stai_ptr) _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_5_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1052928);
    const ai_i8* _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 925696);
    const ai_i32* _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 958464);
    ai_i8* _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1180672);
    ai_i16* _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1016320);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(290, 1, {(stai_ptr) _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(290, 1, {(stai_ptr) _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_5_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_5_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_5_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_5_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_6_conv1x1_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1534848);
    const ai_i8* _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 958976);
    const ai_i32* _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 991744);
    ai_i8* _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1404544);
    ai_i16* _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1532288);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(296, 1, {(stai_ptr) _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2560, _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(296, 1, {(stai_ptr) _separation_separation_1_separation_1_6_conv1x1_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_6_conv1x1_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_6_act_Clip_output_0 */
  {
    
  forward_lite_nl_integer__separation_separation_1_separation_1_6_act_Clip_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_6_act_Clip_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion */
  {
      const ai_i8* _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 1404544);
    ai_float* _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 1021312);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(299, 1, {(stai_ptr) _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32, _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(299, 1, {(stai_ptr) _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_6_act_Clip_output_0_0_0__separation_separation_1_separation_1_6_dwconv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_6_dwconv_Conv_output_0 */
  {
      const ai_float* _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 1021312);
    ai_float* _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 953728);
    const ai_u8* _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_0_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 992768);
    const ai_u8* _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_1_ptr_const_u8 = (ai_u8*)(net_ctx->_weights[0] + 995840);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(302, 1, {(stai_ptr) _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_ptr_const_f32});
    
  forward_lite_conv2d_if32of32wf32_group(_separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_ptr_f32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_0_ptr_const_u8, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_1_ptr_const_u8, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_shape_ch_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_shape_ch_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_shape_w_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_in_0_shape_h_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_shape_w_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_shape_h_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_0_shape_w_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_weight_0_shape_h_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_pad_W_0_const_s32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_pad_H_0_const_s32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_stride_0_const_u16, 129, 1, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_dilation_W_const_u16, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_l_dilation_H_const_u16, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_v_n_groups_const_size);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(302, 1, {(stai_ptr) _separation_separation_1_separation_1_6_dwconv_Conv_output_0_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_6_dwconv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion */
  {
      const ai_float* _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 953728);
    ai_i8* _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 953728);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(302, 1, {(stai_ptr) _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_in_0_ptr_const_f32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(302, 1, {(stai_ptr) _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_6_dwconv_Conv_output_0_0_0__separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0 */
  {
      const ai_i8* _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 953728);
    const ai_i8* _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 996864);
    const ai_i32* _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 1029632);
    ai_i8* _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
    ai_i16* _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 951680);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(305, 1, {(stai_ptr) _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_ptr_const_s8, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_shape_w_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_shape_h_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_shape_ch_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_ptr_const_s8, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_shape_ch_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_shape_w_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_shape_h_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_l_stride_1_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_l_stride_0_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_1_ptr_const_s32, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_fmt_zero_const_s8, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_fmt_zero_const_s8, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_in_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_weight_0_fmt_scale_const_f32, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_l_out_ch_format_const_layer_format_type, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_ptr_s8, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_shape_w_const_u16, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 2048, _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(305, 1, {(stai_ptr) _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_6_Sc_conv_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _separation_separation_1_separation_1_6_Add_output_0 */
  {
    
  forward_lite_eltwise_integer_INT8__separation_separation_1_separation_1_6_Add_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _separation_separation_1_separation_1_6_Add_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _gen_masks_Conv_output_0 */
  {
      const ai_i8* _gen_masks_Conv_output_0_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 951680);
    const ai_i8* _gen_masks_Conv_output_0_t_weight_0_ptr_const_s8 = (ai_i8*)(net_ctx->_weights[0] + 1030144);
    const ai_i32* _gen_masks_Conv_output_0_t_weight_1_ptr_const_s32 = (ai_i32*)(net_ctx->_weights[0] + 1095680);
    ai_i8* _gen_masks_Conv_output_0_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1020160);
    ai_i16* _gen_masks_Conv_output_0_t_scratch_0_ptr_s16 = (ai_i16*)(net_ctx->_activations[0] + 1015552);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(311, 1, {(stai_ptr) _gen_masks_Conv_output_0_t_in_0_ptr_const_s8});
    
  forward_lite_conv2d_deep_sssa8_ch(_gen_masks_Conv_output_0_t_in_0_ptr_const_s8, _gen_masks_Conv_output_0_t_in_0_shape_w_const_u16, _gen_masks_Conv_output_0_t_in_0_shape_h_const_u16, _gen_masks_Conv_output_0_t_in_0_shape_ch_const_u16, _gen_masks_Conv_output_0_t_weight_0_ptr_const_s8, _gen_masks_Conv_output_0_t_out_0_shape_ch_const_u16, _gen_masks_Conv_output_0_t_weight_0_shape_w_const_u16, _gen_masks_Conv_output_0_t_weight_0_shape_h_const_u16, _gen_masks_Conv_output_0_l_stride_1_const_u16, _gen_masks_Conv_output_0_l_stride_0_const_u16, _gen_masks_Conv_output_0_t_weight_1_ptr_const_s32, _gen_masks_Conv_output_0_t_in_0_fmt_zero_const_s8, _gen_masks_Conv_output_0_t_out_0_fmt_zero_const_s8, _gen_masks_Conv_output_0_t_in_0_fmt_scale_const_f32, _gen_masks_Conv_output_0_t_out_0_fmt_scale_const_f32, _gen_masks_Conv_output_0_t_weight_0_fmt_scale_const_f32, _gen_masks_Conv_output_0_l_out_ch_format_const_layer_format_type, _gen_masks_Conv_output_0_t_out_0_ptr_s8, _gen_masks_Conv_output_0_t_out_0_shape_w_const_u16, _gen_masks_Conv_output_0_t_out_0_shape_h_const_u16, 1, 1, 4608, _gen_masks_Conv_output_0_t_scratch_0_ptr_s16);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(311, 1, {(stai_ptr) _gen_masks_Conv_output_0_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _gen_masks_Conv_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Slice_1_output_0 */
  {
    
  forward_lite_slice__Slice_1_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _Slice_1_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion */
  {
      const ai_i8* _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 892416);
    ai_float* _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 509184);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(315, 1, {(stai_ptr) _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_in_0_ptr_const_s8, _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_out_0_ptr_f32, _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_in_0_fmt_scale_const_f32, _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(315, 1, {(stai_ptr) _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _Slice_1_output_0_0_0__activation_1_Sigmoid_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _activation_1_Sigmoid_output_0 */
  {
      ai_handle _activation_1_Sigmoid_output_0_t_out_0_ptr_handle = (ai_handle)(net_ctx->_activations[0] + 509184);
    const ai_handle _activation_1_Sigmoid_output_0_t_in_0_ptr_const_handle = (ai_handle)(net_ctx->_activations[0] + 509184);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(317, 1, {(stai_ptr) _activation_1_Sigmoid_output_0_t_in_0_ptr_const_handle});
    
  forward_lite_nl_sigmoid_if32of32(_activation_1_Sigmoid_output_0_t_out_0_ptr_handle, _activation_1_Sigmoid_output_0_t_in_0_ptr_const_handle, _activation_1_Sigmoid_output_0_t_in_0_shape_ch_h_prod_const_s32, NULL);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(317, 1, {(stai_ptr) _activation_1_Sigmoid_output_0_t_out_0_ptr_handle});
  }
  /* LITE_KERNEL_SECTION END _activation_1_Sigmoid_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Mul_1_output_0 */
  {
    
  forward_lite_eltwise__Mul_1_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _Mul_1_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion */
  {
      const ai_float* _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 509184);
    ai_i8* _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1470976);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(319, 1, {(stai_ptr) _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_in_0_ptr_const_f32, _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_ptr_s8, _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_scale_const_f32, _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(319, 1, {(stai_ptr) _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _Mul_1_output_0_0_0__decoder_1_ConvTranspose_output_0_upsample_conversion */
  /* LITE_KERNEL_SECTION BEGIN _decoder_1_ConvTranspose_output_0_upsample */
  {
    
  forward_lite_upsample_zeros_is8os8__decoder_1_ConvTranspose_output_0_upsample(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _decoder_1_ConvTranspose_output_0_upsample */
  /* LITE_KERNEL_SECTION BEGIN _decoder_1_ConvTranspose_output_0 */
  {
    
  forward_lite_conv2d_integer_SSSA__decoder_1_ConvTranspose_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _decoder_1_ConvTranspose_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Slice_output_0 */
  {
    
  forward_lite_slice__Slice_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _Slice_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion */
  {
      const ai_i8* _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_in_0_ptr_const_s8 = (ai_i8*)(net_ctx->_activations[0] + 0);
    ai_float* _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_out_0_ptr_f32 = (ai_float*)(net_ctx->_activations[0] + 127744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(314, 1, {(stai_ptr) _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_in_0_ptr_const_s8});
    
  forward_lite_node_convert_integer_is8of32(_Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_in_0_ptr_const_s8, _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_out_0_ptr_f32, _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_in_0_fmt_scale_const_f32, _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_in_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(314, 1, {(stai_ptr) _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion_t_out_0_ptr_f32});
  }
  /* LITE_KERNEL_SECTION END _Slice_output_0_0_0__activation_Sigmoid_output_0_conversion */
  /* LITE_KERNEL_SECTION BEGIN _activation_Sigmoid_output_0 */
  {
      ai_handle _activation_Sigmoid_output_0_t_out_0_ptr_handle = (ai_handle)(net_ctx->_activations[0] + 638720);
    const ai_handle _activation_Sigmoid_output_0_t_in_0_ptr_const_handle = (ai_handle)(net_ctx->_activations[0] + 127744);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(316, 1, {(stai_ptr) _activation_Sigmoid_output_0_t_in_0_ptr_const_handle});
    
  forward_lite_nl_sigmoid_if32of32(_activation_Sigmoid_output_0_t_out_0_ptr_handle, _activation_Sigmoid_output_0_t_in_0_ptr_const_handle, _activation_Sigmoid_output_0_t_in_0_shape_ch_h_prod_const_s32, NULL);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(316, 1, {(stai_ptr) _activation_Sigmoid_output_0_t_out_0_ptr_handle});
  }
  /* LITE_KERNEL_SECTION END _activation_Sigmoid_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Mul_output_0 */
  {
    
  forward_lite_eltwise__Mul_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _Mul_output_0 */
  /* LITE_KERNEL_SECTION BEGIN _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion */
  {
      const ai_float* _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_in_0_ptr_const_f32 = (ai_float*)(net_ctx->_activations[0] + 0);
    ai_i8* _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_ptr_s8 = (ai_i8*)(net_ctx->_activations[0] + 1169412);
  
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB(318, 1, {(stai_ptr) _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_in_0_ptr_const_f32});
    
  forward_lite_node_convert_integer_if32os8(_Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_in_0_ptr_const_f32, _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_ptr_s8, _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_shape_h_w_ch_d_prod_const_u32, _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_scale_const_f32, _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_fmt_zero_const_s8);
    
  _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB(318, 1, {(stai_ptr) _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion_t_out_0_ptr_s8});
  }
  /* LITE_KERNEL_SECTION END _Mul_output_0_0_0__decoder_ConvTranspose_output_0_upsample_conversion */
  /* LITE_KERNEL_SECTION BEGIN _decoder_ConvTranspose_output_0_upsample */
  {
    
  forward_lite_upsample_zeros_is8os8__decoder_ConvTranspose_output_0_upsample(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _decoder_ConvTranspose_output_0_upsample */
  /* LITE_KERNEL_SECTION BEGIN _decoder_ConvTranspose_output_0 */
  {
    
  forward_lite_conv2d_integer_SSSA__decoder_ConvTranspose_output_0(net_ctx);
  }
  /* LITE_KERNEL_SECTION END _decoder_ConvTranspose_output_0 */
  return net_ctx->_return_code;
}

/*****************************************************************************/
/*  Getters APIs Section  */
STAI_API_ENTRY
stai_size stai_streaming_dprnn_int8_stateful_qdq_get_context_size()
{
  return (stai_size)STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE;
}

#if defined(HAVE_STREAMING_DPRNN_INT8_STATEFUL_QDQ_INFO)
STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_get_info(
  stai_network* network,
  stai_network_info* info)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, info==NULL, STAI_ERROR_NETWORK_INVALID_INFO, net_ctx->_return_code)

  // Copy of network info struct
  *info = g_streaming_dprnn_int8_stateful_qdq_info;

  return STAI_SUCCESS;
}
#endif


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_get_activations(
  stai_network* network, stai_ptr* activations, stai_size* n_activations)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  _STAI_SET_ERROR(net_ctx, !n_activations, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_activations = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM;
for (stai_size idx=0; activations && (idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM); idx++) {
    // get address of the activations buffers
    activations[idx] = net_ctx->_activations[idx];
  }return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_get_weights(
  stai_network* network, stai_ptr* weights, stai_size* n_weights)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_weights, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_weights = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM;
for (stai_size idx=0; weights && (idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM); idx++) {
    // get address of the weights buffers
    weights[idx] = net_ctx->_weights[idx];
  }return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_get_inputs(
  stai_network* network, stai_ptr* inputs, stai_size* n_inputs)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_inputs, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_inputs = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM;
  for (stai_size idx=0; inputs && (idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM); idx++) {
    inputs[idx] = net_ctx->_inputs[idx];
  }
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_get_outputs(
  stai_network* network, stai_ptr* outputs, stai_size* n_outputs)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_outputs, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  *n_outputs = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_NUM;
  for (stai_size idx=0; outputs && (idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_NUM); idx++) {
    outputs[idx] = net_ctx->_outputs[idx];
  }
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_get_error(
  stai_network* network)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  /* return 1st generated error or STAI_SUCCESS if no errors so far */
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_get_states(
  stai_network* network, stai_ptr* states, stai_size* n_states)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !n_states, STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  /* get the number of internals states (supporting multi-heap also for internal states) */
  *n_states = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_STATES_NUM;

  STAI_UNUSED(states)
return net_ctx->_return_code;
}


/*****************************************************************************/
/*  Setters APIs Section  */

STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_set_activations(
  stai_network* network,
  const stai_ptr* activations,
  const stai_size n_activations)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
const uintptr_t _activations_alignment[] = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_ALIGNMENTS;
  STAI_PRINT("  [stai_streaming_dprnn_int8_stateful_qdq_set_activations] network(%p) activations[%d]: %p\n\n", net_ctx, n_activations, activations)
  _STAI_SET_ERROR(net_ctx, !activations,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_activations!=STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM,
                  STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_NUM, net_ctx->_return_code)

  for (stai_size idx=0; activations && idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_NUM; idx++) {
    STAI_PRINT("  activation[%d]: %p\n", idx, activations[idx])
    _STAI_SET_ERROR(net_ctx, activations[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_ACTIVATIONS_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)activations[idx]) & (_activations_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_activations[idx] = activations[idx];
  }
  net_ctx->_inputs[0] = activations[0] + 1598720;

  net_ctx->_outputs[0] = activations[0] + 1041668;

  net_ctx->_outputs[1] = activations[0] + 1297156;
_stai_streaming_dprnn_int8_stateful_qdq_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_set_weights(
  stai_network* network,
  const stai_ptr* weights,
  const stai_size n_weights)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
const uintptr_t _weights_alignment[] = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_ALIGNMENTS;
  _STAI_SET_ERROR(net_ctx, !weights,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_weights!=STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM,
                  STAI_ERROR_NETWORK_INVALID_WEIGHTS_NUM, net_ctx->_return_code)
  for (stai_size idx=0; weights && idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_WEIGHTS_NUM; idx++) {
    STAI_PRINT("  weight[%d]: %p\n", idx, weights[idx])
    _STAI_SET_ERROR(net_ctx, weights[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_WEIGHTS_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)weights[idx]) & (_weights_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_weights[idx] = weights[idx];
  }_stai_streaming_dprnn_int8_stateful_qdq_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_set_inputs(
  stai_network* network,
  const stai_ptr* inputs,
  const stai_size n_inputs)
{
  const uintptr_t _inputs_alignment[] = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_ALIGNMENTS;
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !inputs,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_inputs!=STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM,
                  STAI_ERROR_NETWORK_INVALID_IN_NUM, net_ctx->_return_code)

  for (stai_size idx=0; inputs && idx<STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_NUM; idx++) {
    STAI_PRINT("  input[%d]: %p\n", idx, inputs[idx])
    _STAI_SET_ERROR(net_ctx, inputs[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_IN_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)inputs[idx]) & (_inputs_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_inputs[idx] = inputs[idx];
  }

  _stai_streaming_dprnn_int8_stateful_qdq_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_set_outputs(
  stai_network* network,
  const stai_ptr* outputs,
  const stai_size n_outputs)
{
  const uintptr_t _outputs_alignment[] = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_ALIGNMENTS;
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  _STAI_SET_ERROR(net_ctx, !outputs,
                  STAI_ERROR_NETWORK_INVALID_API_ARGUMENTS, net_ctx->_return_code)
  _STAI_SET_ERROR(net_ctx, n_outputs!=STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_OUT_NUM,
                  STAI_ERROR_NETWORK_INVALID_OUT_NUM, net_ctx->_return_code)

  for (stai_size idx=0; outputs && idx<n_outputs; idx++) {
    STAI_PRINT("  output[%d]: %p\n", idx, outputs[idx])
    _STAI_SET_ERROR(net_ctx, outputs[idx]==NULL,
                    STAI_ERROR_NETWORK_INVALID_OUT_PTR, net_ctx->_return_code)
    _STAI_SET_ERROR(net_ctx, ((uintptr_t)outputs[idx]) & (_outputs_alignment[idx]-1),
                    STAI_ERROR_INVALID_BUFFER_ALIGNMENT, net_ctx->_return_code)
    net_ctx->_outputs[idx] = outputs[idx];
  }

  _stai_streaming_dprnn_int8_stateful_qdq_check(net_ctx);
  return net_ctx->_return_code;
}


STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_set_states(
  stai_network* network,
  const stai_ptr* states,
  const stai_size n_states)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)

  STAI_UNUSED(states)
  STAI_UNUSED(n_states)
_stai_streaming_dprnn_int8_stateful_qdq_check(net_ctx);
  return net_ctx->_return_code;
}

STAI_API_ENTRY
stai_return_code stai_streaming_dprnn_int8_stateful_qdq_set_callback(
  stai_network* network, const stai_event_cb cb, void* cb_cookie)
{
  _STAI_CONTEXT_ACQUIRE(net_ctx, network)
  STAI_PRINT("  set_callback %p cb %p cookie %p\n", net_ctx, cb, cb_cookie)
  // _STAI_SET_ERROR(net_ctx, cb==NULL, STAI_ERROR_NETWORK_INVALID_CALLBACK, net_ctx->_return_code)
  net_ctx->_callback = cb;
  net_ctx->_callback_cookie = cb_cookie;
  return net_ctx->_return_code;
}

#undef _STAI_SET_ERROR
#undef _STAI_CONTEXT_ALIGNMENT
#undef _STAI_CONTEXT_ACQUIRE
#undef _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_START_CB
#undef _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_EVENT_NODE_STOP_CB
#undef _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_MODEL_SIGNATURE
#undef _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_DATETIME
#undef _STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_COMPILE_DATETIME

