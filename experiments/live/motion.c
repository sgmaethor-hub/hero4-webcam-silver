// SPDX-License-Identifier: GPL-2.0
/* Integration test. Recycle a single V4L2 buffer, just as a
 * consumer draining every queued JPEG would do. No real device required. */
#define main unused_real_main
#include "h4uvc.c"
#undef main
#include <assert.h>

static struct uvc test;
static unsigned char dest[MAX_FRAME];
static int inuse;
static FILE *out;

int __wrap_ioctl(int fd, unsigned long op, void *p)
{
	struct v4l2_buffer *b = p;
	assert(fd == -1);
	if (op == VIDIOC_DQBUF) {
		if (!inuse)
			return -1;
		inuse = 0;
		b->index = 0;
		return 0;
	}
	assert(op == VIDIOC_QBUF && !inuse && b->bytesused <= MAX_FRAME && b->index == 0);
	inuse = 1;
	assert(fwrite(dest, 1, b->bytesused, out) == b->bytesused);
	return 0;
}

int main(void)
{
	pthread_t worker;
	assert(!pthread_create(&worker, NULL, live_worker, NULL));
	test.fd = -1;
	test.streaming = 1;
	test.len[0] = sizeof(dest);
	test.mem[0] = dest;
	for (int pass = 0; pass < 2; pass++) {
		live_reset(pass ? 1920 : 1280);
		struct ts_demux demux;
		ts_demux_init(&demux, on_pes, &test);
		FILE *ts = fopen("motion.ts", "rb");
		assert(ts);
		out = fopen(pass ? "1080.mjpg" : "720.mjpg", "wb");
		assert(out);
		uint8_t pkt[188];
		test.video_pes = 0;
		while (fread(pkt, 1, sizeof(pkt), ts) == sizeof(pkt)) {
			unsigned long prev = test.video_pes;
			ts_demux_packet(&demux, pkt, 0);
			if (prev != test.video_pes)
				usleep(33366);
		}
		ts_demux_flush(&demux, TS_VIDEO);
		live_stats();
		assert(test.video_pes == 120 && live.sent > 20);
		assert(!test.damaged_pes);
		pthread_mutex_lock(&live.lock);
		assert(live.converted > 5 && !live.errors && !live.rejected);
		pthread_mutex_unlock(&live.lock);
		ts_demux_free(&demux);
		fclose(ts);
		fclose(out);
	}
	return 0;
}
