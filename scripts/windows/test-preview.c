// SPDX-License-Identifier: GPL-2.0
#include <assert.h>
#include <stdio.h>
#include "preview.h"

int main(void)
{
	struct preview_state s = {0};
	/* Mode 0, unavailable status, photo mode, disabled preset. */
	assert(!preview_begin(&s, 0, 0, true));
	assert(!preview_begin(&s, 0, -1, true));
	assert(!preview_begin(&s, 0, 1, true));
	assert(!preview_begin(&s, 0, 7, false));
	assert(preview_begin(&s, 0, 7, true));
	assert(!preview_retry_due(&s, 64, 57));
	s.last_restart = 66.33;
	s.recovering = false;
	assert(!preview_begin(&s, 0, 7, true));
	assert(!preview_retry_due(&s, 70, 57));
	assert(!preview_retry_due(&s, 83, 82));

	/* Simulate the recorded disconnect. The second mode 7 is a hypothesis.
	 * A stale status response must not consume the next session's attempt. */
	preview_disconnect(&s);
	assert(!preview_begin(&s, 0, 7, true));
	assert(!preview_begin(&s, 1, 0, true));
	assert(preview_retry_due(&s, 97, 91));
	assert(preview_begin(&s, 1, 7, true));
	assert(!preview_retry_due(&s, 97, 91));
	assert(!preview_begin(&s, 1, 7, true));
	preview_disconnect(&s);
	assert(!preview_begin(&s, 2, 7, true));
	s.recovering = false;
	assert(preview_begin(&s, 2, 7, true));
	puts("OK: mode checks, stale response, retry timing, disconnect and re-arm");
	return 0;
}
