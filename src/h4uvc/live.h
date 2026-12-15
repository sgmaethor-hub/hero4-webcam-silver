// SPDX-License-Identifier: GPL-2.0
/* Single worker for the HERO4 Linux core. Decode one independent 720p
 * access unit at a time. Never block the USB / transport stream loop on
 * codec work. The producer owns the input until busy becomes false. */
#include <setjmp.h>
#include <jpeglib.h>
#include <libavcodec/avcodec.h>
#include <libavutil/log.h>

struct jpeg_output {
	struct jpeg_destination_mgr dst;
	struct jpeg_error_mgr errors;
	struct jpeg_compress_struct encoder;
	jmp_buf abort;
	uint8_t row[8][3840];
};

static struct {
	pthread_mutex_t lock;
	pthread_cond_t ready;
	unsigned epoch, job_epoch, width;
	int busy, failed;
	uint8_t input[MAX_FRAME + AV_INPUT_BUFFER_PADDING_SIZE];
	size_t length, bytes;
	uint8_t jpeg[2][MAX_FRAME];
	unsigned front;
	double stamp;
	unsigned long submitted, converted, errors, rejected, skipped, sent;
} live = {.lock = PTHREAD_MUTEX_INITIALIZER, .ready = PTHREAD_COND_INITIALIZER};

static void jpeg_abort_frame(j_common_ptr c)
{
	struct jpeg_output *out = c->client_data;
	longjmp(out->abort, 1);
}
static void jpeg_noop(j_compress_ptr c) { (void)c; }
static boolean jpeg_full(j_compress_ptr c)
{
	jpeg_abort_frame((j_common_ptr)c);
	return FALSE;
}

/* Source is YUV420p. Feed 4:2:2 to the JPEG encoder without allocating
 * another whole image. Expand each 2 source pixels to 3 for 1080p USB. */
static size_t live_compress(struct jpeg_output *out, const AVFrame *frame,
			    unsigned width, uint8_t *dest, int quality)
{
	struct jpeg_compress_struct *c = &out->encoder;
	memset(c, 0, sizeof(*c));
	c->client_data = out;
	c->err = jpeg_std_error(&out->errors);
	out->errors.error_exit = jpeg_abort_frame;
	if (setjmp(out->abort)) {
		jpeg_destroy_compress(c);
		return 0;
	}
	jpeg_create_compress(c);
	c->dest = &out->dst;
	out->dst.init_destination = jpeg_noop;
	out->dst.empty_output_buffer = jpeg_full;
	out->dst.term_destination = jpeg_noop;
	out->dst.next_output_byte = dest;
	out->dst.free_in_buffer = MAX_FRAME;
	c->image_width = width;
	c->image_height = width == 1280 ? 720 : 1080;
	c->input_components = 3;
	c->in_color_space = JCS_YCbCr;
	jpeg_set_defaults(c);
	jpeg_set_quality(c, quality, TRUE);
	c->comp_info[0].h_samp_factor = 2;
	c->comp_info[0].v_samp_factor = 1;
	c->raw_data_in = TRUE;
	c->dct_method = JDCT_IFAST;
	jpeg_start_compress(c, TRUE);
	while (c->next_scanline < c->image_height) {
		JSAMPROW plane[3][8];
		JSAMPARRAY group[3] = {plane[0],plane[1],plane[2]};
		for (unsigned r = 0; r < 8; r++) {
			unsigned y = c->next_scanline + r;
			if (width == 1920)
				y = y * 2 / 3;
			for (unsigned k = 0; k < 3; k++) {
				uint8_t *src = frame->data[k] + (k ? y/2 : y) * frame->linesize[k];
				if (width == 1280) {
					plane[k][r] = src;
					continue;
				}
				uint8_t *p = out->row[r] + (k == 0 ? 0 : k == 1 ? 1920 : 2880);
				plane[k][r] = p;
				unsigned n = k ? 640 : 1280;
				for (unsigned x = 0; x < n; x += 2) {
					*p++ = src[x];
					*p++ = (src[x] + src[x+1] + 1) >> 1;
					*p++ = src[x+1];
				}
			}
		}
		if (jpeg_write_raw_data(c, group, 8) != 8)
			jpeg_abort_frame((j_common_ptr)c);
	}
	jpeg_finish_compress(c);
	size_t n = MAX_FRAME - out->dst.free_in_buffer;
	jpeg_destroy_compress(c);
	return n;
}

static size_t live_decode(AVCodecContext *ctx, AVFrame *frame, struct jpeg_output *out,
			  unsigned width, uint8_t *dest, int quality)
{
	AVPacket packet = {0};
	packet.data = live.input;
	packet.size = live.length;
	packet.flags = AV_PKT_FLAG_KEY;
	packet.pts = packet.dts = AV_NOPTS_VALUE;
	avcodec_flush_buffers(ctx);
	int rc = avcodec_send_packet(ctx, &packet);
	if (rc >= 0)
		rc = avcodec_receive_frame(ctx, frame);
	if (rc == AVERROR(EAGAIN) && avcodec_send_packet(ctx, NULL) >= 0)
		rc = avcodec_receive_frame(ctx, frame);
	size_t n = 0;
	if (rc >= 0 && frame->width == 1280 && frame->height == 720 &&
	    (frame->format == AV_PIX_FMT_YUV420P || frame->format == AV_PIX_FMT_YUVJ420P) &&
	    frame->linesize[0] >= 1280 && frame->linesize[1] >= 640 && frame->linesize[2] >= 640 &&
	    (frame->flags & AV_FRAME_FLAG_KEY) && !(frame->flags & AV_FRAME_FLAG_CORRUPT) &&
	    !frame->decode_error_flags)
		n = live_compress(out, frame, width, dest, quality);
	av_frame_unref(frame);
	return n;
}

static void *live_worker(void *arg)
{
	(void)arg;
	av_log_set_level(AV_LOG_QUIET);
	const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_H264);
	AVCodecContext *ctx = codec ? avcodec_alloc_context3(codec) : NULL;
	AVFrame *frame = av_frame_alloc();
	static struct jpeg_output out;
	if (!ctx || !frame)
		goto failed;
	ctx->max_pixels = 1344 * 768;
	ctx->thread_count = 1;
	ctx->flags |= AV_CODEC_FLAG_LOW_DELAY;
	ctx->skip_loop_filter = AVDISCARD_ALL;
	ctx->err_recognition = AV_EF_EXPLODE;
	if (avcodec_open2(ctx, codec, NULL) < 0)
		goto failed;

	int quality = 48;
	pthread_mutex_lock(&live.lock);
	for (;;) {
		while (!live.busy)
			pthread_cond_wait(&live.ready, &live.lock);
		if (live.job_epoch != live.epoch) {
			live.busy = 0;
			continue;
		}
		unsigned epoch = live.epoch, width = live.width, back = 1 - live.front;
		pthread_mutex_unlock(&live.lock);
		double start = now_s();
		size_t n = live_decode(ctx, frame, &out, width, live.jpeg[back], quality);
		double finish = now_s();
		pthread_mutex_lock(&live.lock);
		if (epoch == live.epoch && n) {
			live.front = back;
			live.bytes = n;
			live.stamp = finish;
			if (++live.converted == 1 || live.converted % 40 == 0)
				say("live: 720p -> %u, new=%lu, bytes=%zu, q=%d, codec_ms=%.0f",
				    width, live.converted, n, quality, (finish-start)*1000);
			if (n > 81000 && quality > 24)
				quality -= 4;
			else if (n < 56000 && quality < 60)
				quality += 2;
		} else if (epoch == live.epoch) {
			if (++live.errors <= 3)
				say("live: decode or JPEG failed, input=%zu", live.length);
			quality = 30;
		}
		live.busy = 0;
	}
failed:
	say("live: codec init failed");
	av_frame_free(&frame);
	avcodec_free_context(&ctx);
	pthread_mutex_lock(&live.lock);
	live.failed = 1;
	pthread_mutex_unlock(&live.lock);
	return NULL;
}

static void live_reset(unsigned width)
{
	pthread_mutex_lock(&live.lock);
	live.epoch++;
	live.width = width;
	live.bytes = 0;
	live.converted = live.submitted = live.errors = live.skipped = live.sent = live.rejected = 0;
	pthread_mutex_unlock(&live.lock);
}

static void live_stats(void)
{
	pthread_mutex_lock(&live.lock);
	say("live stats: submitted=%lu new=%lu errors=%lu busy_skip=%lu rejected=%lu USB_queued=%lu",
	    live.submitted, live.converted, live.errors, live.skipped, live.rejected, live.sent);
	pthread_mutex_unlock(&live.lock);
}
