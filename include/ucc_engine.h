/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _UCC_ENGINE_H
#define _UCC_ENGINE_H

#ifndef __NR_vstream_manage
/* default syscall number for xsched */
#define __NR_vstream_manage 456
#endif

#include <ascend_hal.h>
#include <linux/xcu_vstream.h>
#include <linux/ioctl.h>

/**
 * NPU IOCTL Interface Definitions
 *
 * IMPORTANT: Review all defines thoroughly before implementing interception
 * of the NPU IOCTL interface.
 *
 * Source: driver/kernel/rms/trs_drv/trs_core/trs_cmd.h
 */
#define TRS_SQCQ_ALLOC	_IOWR('X', 15, struct halSqCqInputInfo)
#define TRS_SQCQ_FREE	_IOW('X', 16, struct halSqCqFreeInfo)
#define TRS_SQCQ_SEND	_IOW('X', 19, struct halTaskSendInfo)

typedef enum {
	ASCEND = 0,
	DEV_TYPE_MAX
} vstream_device_t;

/**
 * VSTREAM_ALLOC - alloc a vstream
 * @args:
 *     Include address, size, vstream_id pointer
 *     callback stream address, size and id are only for Ascend
 * @describe:
 *     Create a queue in userspace and pass its address and size to kernel.
 *     Kernel will map the address to physical memory and return vstream_id.
 *
 * VSTREAM_FREE - free a vstream
 * @args:
 *     Include vstream_id
 *
 * VSTREAM_KICK - notify there are tasks in vstream
 * @args:
 *     Include vstream_id, tail index
 * @describe:
 *     Vstream should be used as a circular queue. Put tasks in vstream and
 *     update tail index. Kernel will schedule these tasks to be executed.
 */
int handle_ioctl(int device, vstream_args_t* vargs, vstream_command_t kcmd);

#endif /* _UCC_ENGINE_H */
