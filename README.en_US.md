# libucc

<div align="center">

**English** | [中文简体](./README.md)

</div>

## description

Encapsulates the vstream_manage syscall and serves as the unified entry for vstream management of XPU card.

## build

Copy the xcu_vstream.h header file from `include/uapi/linux` in the XSched kernel source to `/usr/include/linux`.

```bash
cp xcu_vstream.h /usr/include/linux
```

Type the following command (you'll probably need sudo rights) to generate the shared library libucc_engine.so

```
make clean && make
```

## Instruction

Option 1: Load the shared library at runtime. This only affects the current AI model.

```bash
LD_PRELOAD=<path_to_libucc> <run_model_cmd>
```

Option 2: Configure environment variables. This affects the current shell session.

```bash
export LD_PRELOAD=<path_to_libucc>
<run_model_cmd>
```