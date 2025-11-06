/* SPDX-License-Identifier: GPL-2.0 */
#include <zconf.h>
#include <syscall.h>
#include <errno.h>
#include "ucc_engine.h"

int handle_ioctl(int device, vstream_args_t* vargs, vstream_command_t kcmd)
{
	switch (device) {
	case ASCEND:
		return syscall(__NR_vstream_manage, vargs, kcmd);
	default:
		return -ENODEV;
	}
}
