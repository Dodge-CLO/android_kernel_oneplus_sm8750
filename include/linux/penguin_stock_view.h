#ifndef _LINUX_PENGUIN_STOCK_VIEW_H
#define _LINUX_PENGUIN_STOCK_VIEW_H

#include <linux/cred.h>
#include <linux/limits.h>
#include <linux/sched.h>
#include <uapi/linux/penguin_stock_view.h>

#ifdef CONFIG_PENGUIN_STOCK_VIEW
static inline bool penguin_stock_view_uid_valid(unsigned long uid)
{
	return uid <= INT_MAX && uid % 100000 >= 10000 &&
		uid % 100000 <= 19999;
}

static inline bool penguin_stock_view_active(void)
{
	return READ_ONCE(current->penguin_stock_view_flags) ==
		PENGUIN_STOCK_VIEW_MOUNT_RECORDS &&
		READ_ONCE(current->penguin_stock_view_uid) ==
		__kuid_val(current_euid());
}

long penguin_stock_view_prctl(unsigned long command, unsigned long argument,
			     unsigned long flags, unsigned long reserved);
int penguin_stock_view_mark_mount(unsigned int descriptor);
#else
static inline bool penguin_stock_view_active(void)
{
	return false;
}
#endif

#endif
