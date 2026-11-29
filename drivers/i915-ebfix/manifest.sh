#!/bin/sh
# Runtime fix for the i915 invalid free in eb_relocate_parse_slow() (Bay Trail
# J1900, VA-API encode). Not a kernel driver: an out-of-tree kprobe module whose
# source lives in src/ beside this file, hence the absolute DRIVER_DIRS. It is
# tied to one kernel BUILD, not just one version: it checks the bytes around
# both probe sites and refuses to load (-ENODEV, "unexpected code") on anything
# else, so after a QTS update it fails closed and the loader reports rc=2.
DRIVER_NAME="i915-ebfix"
DRIVER_DESCRIPTION="i915 execbuffer cleanup clamp (mainline ebe162db), QNAP 5.10.60 build 20260514"
# Already =y in QNAP's TS-X51 config; declared because the module cannot exist
# without it.
DRIVER_CONFIGS="CONFIG_KPROBES=y"
DRIVER_DIRS="$DRIVER_ROOT/drivers/i915-ebfix/src"
DRIVER_MODULES="i915_ebfix"
DRIVER_LOAD_ORDER="i915_ebfix"
DRIVER_SEARCH_ROOTS="$DRIVER_ROOT/drivers/i915-ebfix/src"
DRIVER_FIRMWARE=""
DRIVER_REQUIRES=""
