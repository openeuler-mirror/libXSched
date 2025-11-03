/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include <ascend_hal.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdint.h>

typedef int (*ioctl_type)(int, unsigned long, void*);
typedef int (*uda_get_udevid_by_devid_type)(uint32_t, uint32_t*);
typedef drvError_t (*hal_func_3args)(uint32_t, void*, void*);
typedef drvError_t (*hal_func_2args)(uint32_t, void*);

extern int fake_ioctl(int fd, unsigned long cmd, void *arg, uint32_t dev_id, int *is_vstream);

static ioctl_type orig_ioctl = NULL;
static uda_get_udevid_by_devid_type orig_uda_get_udevid_by_devid = NULL;
static void* libascend_hal = NULL;
static void* libc = NULL;

/* All hal function to hook */
static struct {
	hal_func_3args halSqMemGet;
	hal_func_3args halSqCqAllocate;
	hal_func_2args halSqMsgSend;
	hal_func_2args halSqTaskSend;
	hal_func_2args halSqCqFree;
} hal_funcs;

int dev_id_saved = -1;
static volatile int hooks_initialized = 0;

/* Helper function to load symbol with error checking */
static void* load_symbol(void* handle, const char* func_name)
{
	void* sym = dlsym(handle, func_name);
	if (!sym)
		printf("LD_PRELOAD failed: couldn't load %s\n", func_name);

	return sym;
}

int init_hooks(void)
{
	if (hooks_initialized)
		return 0;

	// Load libc
	libc = dlopen("libc.so.6", RTLD_LAZY | RTLD_NOLOAD) ?: dlopen("libc.so.6", RTLD_LAZY);
	if (!libc) {
		printf("LD_PRELOAD failed: couldn't load libc\n");
		return -1;
	}

	// Load libascend_hal
	libascend_hal = dlopen("libascend_hal.so", RTLD_LAZY | RTLD_NOLOAD) ?: dlopen("libascend_hal.so", RTLD_LAZY);
	if (!libascend_hal) {
		printf("LD_PRELOAD failed: couldn't load libascend_hal\n");
		return -1;
	}

	// Load all required symbols
	orig_uda_get_udevid_by_devid = (uda_get_udevid_by_devid_type)
		load_symbol(libascend_hal, "uda_get_udevid_by_devid");
	orig_ioctl = (ioctl_type)load_symbol(libc, "ioctl");

	hal_funcs.halSqMemGet = (hal_func_3args)load_symbol(libascend_hal, "halSqMemGet");
	hal_funcs.halSqCqAllocate = (hal_func_3args)load_symbol(libascend_hal, "halSqCqAllocate");
	hal_funcs.halSqMsgSend = (hal_func_2args)load_symbol(libascend_hal, "halSqMsgSend");
	hal_funcs.halSqTaskSend = (hal_func_2args)load_symbol(libascend_hal, "halSqTaskSend");
	hal_funcs.halSqCqFree = (hal_func_2args)load_symbol(libascend_hal, "halSqCqFree");

	hooks_initialized = 1;
	return 0;
}

static int ensure_initialized(void)
{
	if (!hooks_initialized)
		return init_hooks();

	return 0;
}

/* Mapping dev id */
static int map_device_id(uint32_t devId)
{
	uint32_t phy_devId = devId;

	if (orig_uda_get_udevid_by_devid) {
#ifdef __linux__
		if (orig_uda_get_udevid_by_devid(devId, &phy_devId) != DRV_ERROR_NONE) {
			printf("get phys failed, devId(%u)\n", devId);
			return -1;
		}
		dev_id_saved = phy_devId;
#endif
	}

	return 0;
}

/* HAL wrapper */
#define DEFINE_HAL_WRAPPER(func_name, ...) \
	do { \
		if (ensure_initialized() != 0) { \
			printf("ERROR: Initialization failed in %s\n", #func_name); \
			return -1; \
		} \
		\
		int ret = map_device_id(devId); \
		if (ret < 0) \
			return DRV_ERROR_INVALID_DEVICE; \
		\
		if (!hal_funcs.func_name) { \
			printf("LD_PRELOAD failed: %s not available\n", #func_name); \
			return -1; \
		} \
		return hal_funcs.func_name(devId, ##__VA_ARGS__); \
	} while (0)

drvError_t halSqMemGet(uint32_t devId, struct halSqMemGetInput* in, struct halSqMemGetOutput* out)
{
	DEFINE_HAL_WRAPPER(halSqMemGet, in, out);
}

drvError_t halSqCqAllocate(uint32_t devId, struct halSqCqInputInfo* in, struct halSqCqOutputInfo* out)
{
	DEFINE_HAL_WRAPPER(halSqCqAllocate, in, out);
}

drvError_t halSqMsgSend(uint32_t devId, struct halSqMsgInfo* info)
{
	DEFINE_HAL_WRAPPER(halSqMsgSend, info);
}

drvError_t halSqTaskSend(uint32_t devId, struct halTaskSendInfo* info)
{
	DEFINE_HAL_WRAPPER(halSqTaskSend, info);
}

drvError_t halSqCqFree(uint32_t devId, struct halSqCqFreeInfo* info)
{
	DEFINE_HAL_WRAPPER(halSqCqFree, info);
}

/* Intercepting the ioctl interface in libc */
int ioctl(int fd, unsigned long cmd, void* ioctl_arg)
{
	int is_vstream = 0, ret;

	if (ensure_initialized() != 0) {
		printf("ERROR: Initialization failed in %s\n", __func__);
		return -1;
	}

	if (!orig_ioctl) {
		printf("Original ioctl not available\n");
		return -1;
	}

	ret = fake_ioctl(fd, cmd, ioctl_arg, dev_id_saved, &is_vstream);
	if (is_vstream)
		return ret;

	return orig_ioctl(fd, cmd, ioctl_arg);
}
