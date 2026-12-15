// SPDX-License-Identifier: GPL-2.0
#define main unused_real_main
#include "h4uvc.c"
#undef main
#include <assert.h>

static int queued;
static struct uvc test;
static unsigned char dest[MAX_FRAME], sample[MAX_FRAME];
int __wrap_ioctl(int fd, unsigned long op, void *p)
{
	assert(fd == -1);
	if (op == VIDIOC_DQBUF)
		return -1;
	assert(op == VIDIOC_QBUF);
	struct v4l2_buffer *b = p;
	assert(b->index == 0 && b->bytesused <= MAX_FRAME && b->bytesused > 1000);
	assert(dest[0] == 255 && dest[1] == 216 && dest[b->bytesused-2] == 255 && dest[b->bytesused-1] == 217);
	char path[64];
	snprintf(path,sizeof(path),"result-%d.jpg",queued++);
	FILE *out = fopen(path,"wb");
	assert(out && fwrite(dest,1,b->bytesused,out)==b->bytesused);
	fclose(out);
	return 0;
}
int main(int argc, char **argv)
{
	assert(argc>=3);
	test.fd=-1; test.streaming=1; test.len[0]=sizeof(dest); test.mem[0]=dest;
	FILE *wrong=fopen("wrong.264","rb");
	assert(wrong);
	size_t count=fread(sample,1,sizeof(sample),wrong);
	assert(count && feof(wrong));
	fclose(wrong);
	live_reset(1920);
	queue_frame(&test,sample,count,0);
	assert(!live.submitted && live.rejected==1 && !queued);
	pthread_t worker;
	assert(!pthread_create(&worker,NULL,live_worker,NULL));
	for (int idx=1;idx<argc;idx++) {
		FILE *fp=fopen(argv[idx],"rb");
		assert(fp);
		size_t n=fread(sample,1,sizeof(sample),fp);
		assert(n && feof(fp));
		fclose(fp);
		for (int pass=0;pass<2;pass++) {
			live_reset(pass ? 1920 : 1280);
			test.queued[0]=0;
			test.video_pes=0;
			queue_frame(&test,sample,n,1);
			queue_frame(&test,sample,MAX_FRAME+1,0);
			assert(!live.submitted && !live.bytes);
			queue_frame(&test,sample,n,0);
			assert(live.submitted==1);
			int ok=0;
			for (int i=0;i<8000;i++) {
				pthread_mutex_lock(&live.lock);
				ok=!live.busy && live.bytes;
				int err=live.failed || live.errors;
				pthread_mutex_unlock(&live.lock);
				assert(!err);
				if (ok) break;
				usleep(1000);
			}
			assert(ok && live.converted==1);
			uint8_t delta[]={0,0,1,0x41,0x80};
			pthread_mutex_lock(&live.lock);
			live.stamp = now_s()-2;
			pthread_mutex_unlock(&live.lock);
			queue_frame(&test,delta,sizeof(delta),0);
			assert(!test.queued[0]);
			pthread_mutex_lock(&live.lock);
			live.stamp = now_s();
			pthread_mutex_unlock(&live.lock);
			queue_frame(&test,delta,sizeof(delta),0);
			assert(test.queued[0] && live.sent==1);
			live_stats();
			live_reset(0);
			assert(!live.bytes);
		}
	}
	assert(queued==2*(argc-1));
	printf("PASS: %d conversions using ARM decoder, JPEG and mock V4L2\n",queued);
	return 0;
}
