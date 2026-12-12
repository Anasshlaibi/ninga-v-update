CC ?= gcc
CROSS_CC ?= aarch64-linux-gnu-gcc
CFLAGS ?= -O3 -Wall -Wextra -Werror -pthread -D_GNU_SOURCE
LDFLAGS ?= -pthread
QEMU_AARCH64 ?= $(shell command -v qemu-aarch64-static || command -v qemu-aarch64 || echo qemu-aarch64-static)

HOST_TARGETS = vraw_daemon storage/cinemadng_ring_writer tests/test_neon_bayer_pack
ARM64_TARGETS = vraw_daemon_arm64 storage/cinemadng_ring_writer_arm64 libfakecopro_arm64.so tests/test_neon_bayer_pack_arm64
SSD_BIN_DIR = ../deploy/ssd_payload/verdanove/bin

.PHONY: all arm64 ssd-payload clean test test-neon

all: $(HOST_TARGETS)

arm64: $(ARM64_TARGETS)

ssd-payload: vraw_daemon_arm64 libfakecopro_arm64.so
	cp -f vraw_daemon_arm64 $(SSD_BIN_DIR)/vraw_daemon_arm64
	cp -f libfakecopro_arm64.so $(SSD_BIN_DIR)/libfakecopro.so

vraw_daemon: vraw_daemon.c neon_bayer_pack.h
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

storage/cinemadng_ring_writer: storage/cinemadng_ring_writer.c neon_bayer_pack.h
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

vraw_daemon_arm64: vraw_daemon.c neon_bayer_pack.h
	$(CROSS_CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

storage/cinemadng_ring_writer_arm64: storage/cinemadng_ring_writer.c neon_bayer_pack.h
	$(CROSS_CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

libfakecopro_arm64.so: ../reverse-engineering/video-pipeline/fake_copro_interceptor.c atomos_copro_abi.h
	$(CROSS_CC) -shared -fPIC -O2 -Wall -Wextra -Werror -I. $< -o $@ -ldl

tests/test_neon_bayer_pack: tests/test_neon_bayer_pack.c neon_bayer_pack.h
	$(CC) -O3 -Wall -Wextra -Werror $< -o $@

tests/test_neon_bayer_pack_arm64: tests/test_neon_bayer_pack.c neon_bayer_pack.h
	$(CROSS_CC) -O3 -Wall -Wextra -Werror $< -o $@

test-neon: tests/test_neon_bayer_pack tests/test_neon_bayer_pack_arm64
	./tests/test_neon_bayer_pack
	$(QEMU_AARCH64) -L /usr/aarch64-linux-gnu ./tests/test_neon_bayer_pack_arm64

test: vraw_daemon
	./vraw_daemon --standalone 24 /tmp/vraw_daemon_test

clean:
	rm -f $(HOST_TARGETS) $(ARM64_TARGETS)

