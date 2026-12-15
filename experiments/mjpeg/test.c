// SPDX-License-Identifier: GPL-2.0
#define main unused_h4uvc_main
#include "h4uvc.c"
#undef main
#include <assert.h>

static struct uvc test;
static int queued, selected, fail_next;
static unsigned char expected_buf[65536];

int __wrap_ioctl(int fd, unsigned long op, void *p)
{
	assert(fd == -1);
	if (op == VIDIOC_DQBUF)
		return -1;
	if (op == VIDIOC_QBUF) {
		struct v4l2_buffer *b = p;
		assert(b->index < NBUFS && !test.queued[b->index]);
		if (fail_next) {
			fail_next=0;
			errno=EAGAIN;
			return -1;
		}
		char file[96];
		snprintf(file,sizeof(file),"experiments/mjpeg/frames/%d-%d.jpg",frames[selected].width,(queued/15)%4);
		FILE *fp=fopen(file,"rb");
		assert(fp);
		size_t n=fread(expected_buf,1,sizeof(expected_buf),fp);
		assert(n == b->bytesused && feof(fp) && !memcmp(test.mem[b->index],expected_buf,n));
		fclose(fp);
		queued++;
	} else if (op == VIDIOC_S_FMT) {
		struct v4l2_pix_format *fmt = &((struct v4l2_format *)p)->fmt.pix;
		assert(fmt->pixelformat == V4L2_PIX_FMT_MJPEG && fmt->sizeimage == MAX_FRAME);
		assert(fmt->width == (unsigned)frames[selected].width && fmt->height == (unsigned)frames[selected].height);
	} else if (op == VIDIOC_QUERYBUF) {
		((struct v4l2_buffer *)p)->length = MAX_FRAME;
	} else if (op == UVCIOC_SEND_RESPONSE) {
		assert(((struct uvc_request_data *)p)->length == 34);
	} else {
		assert(op == VIDIOC_REQBUFS || op == VIDIOC_STREAMON || op == VIDIOC_STREAMOFF);
	}
	return 0;
}
void *__wrap_mmap(void *p,size_t l,int prot,int flags,int fd,off_t off) {return calloc(1,l);}
int __wrap_munmap(void *p,size_t l) {free(p); return 0;}

int main(void)
{
	test.fd=-1;
	uint8_t dummy[] = {0,0,1,0x65,0x80};
	queue_frame(&test,dummy,sizeof(dummy),0);
	assert(!queued);
	for (int run=0;run<3;run++) {
		selected=1+(run%2);
		queued=0;
		for (int cs=1;cs<=2;cs++) {
			struct usb_ctrlrequest req={.bRequestType=0x21,.bRequest=UVC_SET_CUR,.wIndex=3,.wValue=cs<<8,.wLength=34};
			handle_setup(&test,&req);
			struct uvc_streaming_control c;
			fill_control(&c);
			assert(sizeof(c)==34 && c.dwFrameInterval==333667 && c.dwMaxVideoFrameSize==MAX_FRAME);
			c.bFrameIndex=selected;
			struct uvc_request_data d={.length=34};
			memcpy(d.data,&c,sizeof(c));
			handle_data(&test,&d);
		}
		assert(test.streaming && !test.pattern_count && !test.frames);
		fail_next=1;
		queue_frame(&test,dummy,sizeof(dummy),0);
		assert(!queued && !test.pattern_count);
		for (int i=0;i<120;i++) {
			memset(test.queued,0,sizeof(test.queued));
			queue_frame(&test,dummy,sizeof(dummy),i%2);
		}
		assert(queued==120 && test.pattern_count==120);
		memset(test.queued,1,sizeof(test.queued));
		queue_frame(&test,dummy,sizeof(dummy),0);
		assert(test.dropped==2 && queued==120);
	}
	stream_off(&test);
	queue_frame(&test,dummy,sizeof(dummy),0);
	assert(queued==120 && test.commits==3 && !test.streaming);
	puts("PASS: probe/commit, 360 exact MJPEG frames, both sizes, failed QBUF, full queue, stop");
}
