target = libucc_engine.so
cc = gcc
srcs = $(wildcard ./src/*.c)
objs = $(patsubst %c, %o, $(srcs))
INCLUDES = -I./include/ -I/usr/local/Ascend/driver/kernel/inc/driver/
CFLAGS = -ldl -shared -fPIC

all: $(target)
$(target): $(objs)
	$(cc) $(CFLAGS) $(objs) -o $@

%.o: %.c
	$(cc) -c $(INCLUDES) $(CFLAGS) $^ -o $@

clean:
	rm -f $(target) $(objs)
