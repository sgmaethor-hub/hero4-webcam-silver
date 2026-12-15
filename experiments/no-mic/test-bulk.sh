#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# Compile the production encoder and diagnostic function with a host queue stub.
set -euo pipefail
dir=$1
src=src/h4cam/uvc_video.c
{
cat <<'C'
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>
typedef unsigned char u8;
#define UVC_STREAM_EOH 0x80
#define UVC_STREAM_EOF 2
#define UVC_STREAM_FID 1
#define UVC_BUF_STATE_DONE 1
#define min(x,y) ((x)<(y)?(x):(y))
#define container_of(p,t,f) ((t *)((char *)(p)-offsetof(t,f)))
#define spin_lock_irqsave(l,f) ((f)=0)
#define spin_unlock_irqrestore(l,f) ((void)(f))
#define printk printf
#define KERN_INFO ""
struct uvc_video_queue { void *mem; unsigned buf_used; };
struct uvc_video { struct uvc_video_queue queue; unsigned fid,req_size,payload_size,max_payload_size; };
struct uvc_device { struct uvc_video video; unsigned bulk_complete,bulk_eof,bulk_short; };
struct uvc_buffer { struct { unsigned bytesused; struct { unsigned offset; } m; } buf; int state; };
struct usb_request { void *buf; unsigned length,actual,zero; };
static void uvc_queue_next_buffer(struct uvc_video_queue *q,struct uvc_buffer *b)
{ assert(q->buf_used==0 && b->state==1); }
C
sed -n '/^uvc_video_encode_header(/,/^}/p; /^uvc_video_encode_data(/,/^}/p; /^uvc_video_encode_bulk(/,/^}/p; /^static void h4_bulk_trace(/,/^}/p' "$src" |
    sed -e '/^uvc_video_encode_header(/i static int' -e '/^uvc_video_encode_data(/i static int' -e '/^uvc_video_encode_bulk(/i static void'
cat <<'C'
int main(int argc, char **argv)
{
    struct uvc_device dev = {0};
    struct uvc_video *video=&dev.video;
    u8 image[65536], packet[16384];
    struct usb_request req = {.buf=packet};
    video->queue.mem=image;
    video->req_size=video->max_payload_size=sizeof(packet);
    assert(argc==9);
    for (unsigned n=0;n<40;n++) for (int i=1;i<argc;i++) {
        struct uvc_buffer buf={0};
        FILE *fp=fopen(argv[i],"rb"); assert(fp);
        unsigned size=buf.buf.bytesused=fread(image,1,sizeof(image),fp);
        assert(feof(fp) && size>0);
        fclose(fp);
        unsigned pos=0, fid=video->fid, count=0;
        while (!buf.state) {
            uvc_video_encode_bulk(&req,video,&buf);
            assert(req.length>2 && req.length<=sizeof(packet) && packet[0]==2);
            assert(pos+req.length-2<=size);
            assert(memcmp(image+pos, packet+2, req.length-2)==0);
            pos+=req.length-2;
            assert(packet[1]==(0x80|fid|(pos==size?2:0)));
            req.actual=req.length;
            h4_bulk_trace(video,&req);
            count++;
        }
        assert(pos==size && video->fid==(fid^1));
        assert(count==(size>40000?4:2));
    }
    assert(dev.bulk_complete==960 && dev.bulk_eof==320 && dev.bulk_short==0);
    req.actual=1;
    h4_bulk_trace(video,&req);
    assert(dev.bulk_short==1 && dev.bulk_eof==320);
    h4_bulk_trace(video,NULL);
    assert(!dev.bulk_complete && !dev.bulk_short && !dev.bulk_eof);
    puts("PASS: 320 exact JPEGs, 960 payloads, FID/EOF, short event and reset");
}
C
} > "$dir/bulk.c"
gcc -std=gnu99 -Wall -Wextra -Werror -Wno-sign-compare -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie "$dir/bulk.c" -o "$dir/bulk"
"$dir/bulk" experiments/mjpeg/frames/*.jpg
