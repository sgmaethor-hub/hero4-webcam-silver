// SPDX-License-Identifier: GPL-2.0
/* Host-only test. Link just the live queue path. No hardware/network calls. */
#define main unused_h4uvc_main
#include "h4uvc.c"
#undef main
#include <assert.h>

static int queued;
int __wrap_ioctl(int fd, unsigned long op, void *p)
{
	assert(fd == -1);
	if (op == VIDIOC_DQBUF)
		return -1;
	assert(op == VIDIOC_QBUF);
	assert(((struct v4l2_buffer *)p)->bytesused > 0);
	queued++;
	return 0;
}

/* Parameter sets generated with libx264 Main, 30000/1001. Mock slice payload.
 * Optional file arguments exercise the same logic with complete IDRs. */
static uint8_t hd[65536] = {
	0,0,0,1,0x67,0x4d,0x40,0x1f,0xec,0xa0,0x28,2,0xdd,0x80,0x88,0,
	0,0x1f,0x48,0,7,0x53,0,0x78,0xc1,0x8c,0xb0,0,0,0,1,0x68,
	0xeb,0xe3,0xcb,0x20,0,0,1,0x65,0x80
};
static uint8_t full[65536] = {
	0,0,0,1,0x67,0x4d,0x40,0x28,0xec,0xa0,0x3c,1,0x13,0xf2,0xe0,0x22,
	0,0,7,0xd2,0,1,0xd4,0xc0,0x1e,0x30,0x63,0x2c,0,0,0,1,
	0x68,0xeb,0xe3,0xcb,0x20,0,0,1,0x65,0x80
};
static size_t read_au(const char *path, uint8_t *out)
{
	FILE *file = fopen(path, "rb");
	assert(file);
	size_t n = fread(out, 1, 65536, file);
	assert(n && feof(file));
	fclose(file);
	return n;
}

static void switch_to(int index, uint8_t *old, size_t oldlen, uint8_t *target, size_t len)
{
	static uint8_t buf[NBUFS][65536];
	struct uvc u = {.fd = -1, .streaming = 1, .need_idr = 1, .first_idr = 1, .switched = 1};
	u.commit.bFrameIndex = index;
	for (unsigned i = 0; i < NBUFS; i++) {
		u.mem[i] = buf[i];
		u.len[i] = sizeof(buf[i]);
	}
	uint8_t delta[] = {0,0,1,0x41,0x80};
	uint8_t missing[] = {0,0,1,0x65,0x80};
	queued = 0;
	queue_frame(&u, old, oldlen, 0);
	queue_frame(&u, missing, sizeof(missing), 0);
	queue_frame(&u, delta, sizeof(delta), 0);
	queue_frame(&u, target, len, 1);
	assert(!queued && u.dropped == 4 && u.held_idrs == 2 && u.need_idr);
	queue_frame(&u, target, len, 0);
	assert(queued == 1 && !u.first_idr && !u.need_idr);
	unsigned w, h;
	assert(idr_size(buf[0], sizeof(buf[0]), &w, &h));
	assert(w == (unsigned)frames[index].width && h == (unsigned)frames[index].height);
	queue_frame(&u, delta, sizeof(delta), 0);
	queue_frame(&u, old, oldlen, 0);
	queue_frame(&u, delta, sizeof(delta), 0);
	assert(queued == 2 && u.need_idr);
	queue_frame(&u, target, len, 0);
	assert(queued == 3 && !u.need_idr);
}

int main(int argc, char **argv)
{
	size_t a = 41, b = 40;
	if (argc == 3) {
		a = read_au(argv[1], full);
		b = read_au(argv[2], hd);
	}
	unsigned w, h;
	for (size_t i = 0; i < 38; i++)
		assert(!idr_size(full, i, &w, &h));
	uint8_t bad[] = {0,0,1,0x67,77,0,40,0,0,0,0,0,0,0,1,0x68,0,0,1,0x65};
	assert(!idr_size(bad, sizeof(bad), &w, &h));
	assert(idr_size(full, a, &w, &h) && w == 1920 && h == 1080);
	assert(idr_size(hd, b, &w, &h) && w == 1280 && h == 720);
	/* Cold start must still queue a clean 1080p IDR. */
	static uint8_t out[65536];
	struct uvc fresh = {.fd = -1, .streaming = 1, .need_idr = 1, .first_idr = 1};
	fresh.commit.bFrameIndex = 1;
	fresh.mem[0] = out;
	fresh.len[0] = sizeof(out);
	queue_frame(&fresh, full, a, 0);
	assert(queued == 1 && !fresh.need_idr && !fresh.first_idr);
	switch_to(2, full, a, hd, b);
	switch_to(1, hd, b, full, a);
	puts("PASS 1080p -> 720p -> 1080p, stale, missing, damaged and recovery cases");
	return 0;
}
