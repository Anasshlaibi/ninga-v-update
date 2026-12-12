CC ?= gcc
CROSS_CC ?= aarch64-linux-gnu-gcc
CFLAGS ?= -O3 -Wall -Wextra -pthread -D_GNU_SOURCE
LDFLAGS ?= -pthread

HOST_TARGETS = vraw_daemon storage/cinemadng_ring_writer
ARM64_TARGETS = vraw_daemon_arm64 storage/cinemadng_ring_writer_arm64 libfakecopro_arm64.so
SSD_BIN_DIR = ../deploy/ssd_payload/verdanove/bin

.PHONY: all arm64 ssd-payload clean test

all: $(HOST_TARGETS)

arm64: $(ARM64_TARGETS)

ssd-payload: vraw_daemon_arm64 libfakecopro_arm64.so
	cp -f vraw_daemon_arm64 $(SSD_BIN_DIR)/vraw_daemon_arm64
	cp -f libfakecopro_arm64.so $(SSD_BIN_DIR)/libfakecopro.so

vraw_daemon: vraw_daemon.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

storage/cinemadng_ring_writer: storage/cinemadng_ring_writer.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

vraw_daemon_arm64: vraw_daemon.c
	$(CROSS_CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

storage/cinemadng_ring_writer_arm64: storage/cinemadng_ring_writer.c
	$(CROSS_CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

libfakecopro_arm64.so: ../reverse-engineering/video-pipeline/fake_copro_interceptor.c atomos_copro_abi.h
	$(CROSS_CC) -shared -fPIC -O2 -Wall -Wextra -Werror -I. $< -o $@ -ldl

test: vraw_daemon
	./vraw_daemon --standalone 24 /tmp/vraw_daemon_test

clean:
	rm -f $(HOST_TARGETS) $(ARM64_TARGETS)

