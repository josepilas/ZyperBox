/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_P281_TV_FIT_H
#define ZYPEROS_P281_TV_FIT_H

#include <stdbool.h>

/* The HDMI mode stays fixed; this sets the launcher's whole menu picture
 * to a centered percentage inside that mode. 100 is exactly the original
 * picture, 80 reserves ten percent at each edge. */
#define P281_TV_FIT_MIN 80
#define P281_TV_FIT_MAX 100
#define P281_TV_FIT_STEP 5

typedef struct { int x, y, w, h; } p281_tv_rect;

static inline int p281_tv_fit_valid(int percent)
{
	if (percent < P281_TV_FIT_MIN || percent > P281_TV_FIT_MAX ||
	    percent % P281_TV_FIT_STEP != 0)
		return P281_TV_FIT_MAX;
	return percent;
}

static inline int p281_tv_fit_step(int percent, int direction, bool cycle)
{
	int next;

	percent = p281_tv_fit_valid(percent);
	if (cycle)
		return percent == P281_TV_FIT_MIN ? P281_TV_FIT_MAX : percent - P281_TV_FIT_STEP;
	next = percent + direction * P281_TV_FIT_STEP;
	return next < P281_TV_FIT_MIN || next > P281_TV_FIT_MAX ? percent : next;
}

static inline p281_tv_rect p281_tv_fit_rect(int w, int h, int percent)
{
	percent = p281_tv_fit_valid(percent);
	int width = w * percent / 100, height = h * percent / 100;

	return (p281_tv_rect){ (w - width) / 2, (h - height) / 2, width, height };
}

#endif
