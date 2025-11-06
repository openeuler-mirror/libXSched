/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE

#include <stdio.h>
#include <string.h>
#include "ucc_engine.h"

static int trs_sqcq_alloc(void *arg, uint32_t dev_id, int fd, int *is_vstream)
{
	struct halSqCqInputInfo *input = (struct halSqCqInputInfo *)arg;
	vstream_args_t v_arg = {0};
	int ret;

	if (input->type != DRV_NORMAL_TYPE && input->type != DRV_LOGIC_TYPE) {
		*is_vstream = 0;
		return 0;
	}

	v_arg.fd = fd;
	v_arg.dev_id = dev_id;
	v_arg.channel_id = input->tsId;
	v_arg.payload_size = sizeof(struct halSqCqInputInfo);
	v_arg.va_args.user_stream_id = input->info[0];
	v_arg.va_args.type = input->type;

	if (v_arg.payload_size > PAYLOAD_SIZE_MAX) {
		printf("payload size %u overflow\n", v_arg.payload_size);
		return -1;
	}

	memcpy(v_arg.payload, input, sizeof(*input));
	ret = handle_ioctl(ASCEND, &v_arg, VSTREAM_ALLOC);
	if (ret != 0) {
		printf("vstream_alloc failed, (ret=%d)\n", ret);
		return ret;
	}

	memcpy(input, v_arg.payload, sizeof(*input));
	return 0;
}

static int trs_sqcq_free(void *arg, uint32_t dev_id, int fd, int *is_vstream)
{
	struct halSqCqFreeInfo *input = (struct halSqCqFreeInfo *)arg;
	vstream_args_t v_arg = {0};
	int ret;

	if (input->type != DRV_NORMAL_TYPE) {
		*is_vstream = 0;
		return 0;
	}

	v_arg.fd = fd;
	v_arg.dev_id = dev_id;
	v_arg.channel_id = input->tsId;
	v_arg.sq_id = input->sqId;
	v_arg.cq_id = input->cqId;

	v_arg.payload_size = sizeof(struct halSqCqFreeInfo);
	if (v_arg.payload_size > PAYLOAD_SIZE_MAX) {
		printf("payload size %u overflow\n", v_arg.payload_size);
		return -1;
	}

	memcpy(v_arg.payload, input, sizeof(*input));
	ret = handle_ioctl(ASCEND, &v_arg, VSTREAM_FREE);
	if (ret != 0) {
		printf("vstream_free failed, (ret=%d)\n", ret);
		return ret;
	}

	return 0;
}

static int trs_sqcq_send(void *arg, uint32_t dev_id, int fd, int *is_vstream)
{
	struct halTaskSendInfo *input = (struct halTaskSendInfo *)arg;
	vstream_args_t v_arg = {0};
	int ret;

	v_arg.dev_id = dev_id;
	v_arg.channel_id = input->tsId;
	v_arg.sq_id = input->sqId;
	v_arg.vk_args.sqe_num = input->sqe_num;
	v_arg.vk_args.timeout = input->timeout;

	memcpy(v_arg.vk_args.sqe, input->sqe_addr, XCU_SQE_SIZE_MAX);
	ret = handle_ioctl(ASCEND, &v_arg, VSTREAM_KICK);
	if (ret != 0) {
		printf("vstream_kick failed, (ret=%d)\n", ret);
		return ret;
	}

	return 0;
}

int fake_ioctl(int fd, unsigned long cmd, void *arg, uint32_t dev_id, int *is_vstream)
{
	int ret = 0;

	if (dev_id < 0) {
		*is_vstream = 0;
		return 0;
	}

	*is_vstream = 1;
	switch (cmd) {
	case TRS_SQCQ_ALLOC:
		ret = trs_sqcq_alloc(arg, dev_id, fd, is_vstream);
		break;
	case TRS_SQCQ_FREE:
		ret = trs_sqcq_free(arg, dev_id, fd, is_vstream);
		break;
	case TRS_SQCQ_SEND:
		ret = trs_sqcq_send(arg, dev_id, fd, is_vstream);
		break;
	default:
		*is_vstream = 0;
		break;
	}

	/* Fall back to the original driver if interception fails. */
	if (ret != 0)
		*is_vstream = 0;
	return ret;
}
