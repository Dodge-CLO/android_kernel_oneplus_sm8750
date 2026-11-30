#include <linux/capability.h>
#include <linux/errno.h>
#include <linux/penguin_stock_view.h>
#include <linux/sched/signal.h>
#include <linux/user_namespace.h>

long penguin_stock_view_prctl(unsigned long command, unsigned long argument,
			     unsigned long flags, unsigned long reserved)
{
	if (current_user_ns() != &init_user_ns ||
	    !uid_eq(current_euid(), GLOBAL_ROOT_UID) ||
	    !capable(CAP_SYS_ADMIN))
		return -EINVAL;
	if (reserved)
		return -EINVAL;

	switch (command) {
	case PENGUIN_STOCK_VIEW_QUERY:
		if (argument || flags)
			return -EINVAL;
		return PENGUIN_STOCK_VIEW_ABI;
	case PENGUIN_STOCK_VIEW_PREPARE:
		if (!penguin_stock_view_uid_valid(argument) ||
		    flags != PENGUIN_STOCK_VIEW_MOUNT_RECORDS || !current->mm)
			return -EINVAL;
		if (get_nr_threads(current) != 1)
			return -EBUSY;
		if (READ_ONCE(current->penguin_stock_view_flags))
			return -EALREADY;
		WRITE_ONCE(current->penguin_stock_view_uid, argument);
		WRITE_ONCE(current->penguin_stock_view_flags, flags);
		return 0;
	case PENGUIN_STOCK_VIEW_MARK_MOUNT:
		if (argument > INT_MAX || flags ||
		    READ_ONCE(current->penguin_stock_view_flags) !=
		    PENGUIN_STOCK_VIEW_MOUNT_RECORDS)
			return -EINVAL;
		if (get_nr_threads(current) != 1)
			return -EBUSY;
		return penguin_stock_view_mark_mount(argument);
	default:
		return -EINVAL;
	}
}
