// SPDX-License-Identifier: GPL-2.0
#pragma once
#include <stdbool.h>

/* Call under the preview lock. Do not retry the blocking preset on every
 * poll while the camera remains in USB mode. A disconnect arms one new try. */
struct preview_state {
	unsigned int generation;
	bool handled, recovering;
	double last_restart;
};

static inline void preview_disconnect(struct preview_state *s)
{
	s->generation++;
	s->handled = false;
}

static inline bool preview_begin(struct preview_state *s, unsigned int generation, int mode, bool preset)
{
	if (!preset || mode != 7 || s->generation != generation || s->handled || s->recovering)
		return false;
	s->handled = true;
	s->recovering = true;
	return true;
}

static inline bool preview_retry_due(const struct preview_state *s, double now, double last_rx)
{
	return !s->recovering && now - last_rx > 5 && now - s->last_restart > 10;
}
