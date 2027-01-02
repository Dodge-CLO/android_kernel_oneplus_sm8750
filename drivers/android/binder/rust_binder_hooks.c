// SPDX-License-Identifier: GPL-2.0-only
/*
 * Rust Binder vendor hooks. Separate from rust_binder_events.c, as both
 * headers use the rust_binder trace system.
 */

#include "rust_binder.h"

#ifdef CONFIG_ANDROID_VENDOR_HOOKS
#define CREATE_TRACE_POINTS
#define CREATE_RUST_TRACE_POINTS
#include <trace/hooks/rust_binder.h>

EXPORT_SYMBOL_GPL(RUST_BINDER_LAYOUT);
EXPORT_TRACEPOINT_SYMBOL_GPL(android_vh_rust_binder_set_priority);
EXPORT_TRACEPOINT_SYMBOL_GPL(android_vh_rust_binder_restore_priority);
#endif
