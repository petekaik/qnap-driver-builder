# Changelog

Newest first.

## Unreleased

- New `i915-ebfix` driver family: a kprobe module that stops the i915 invalid free which crashed the NAS kernel on 2026-11-27, so Jellyfin hardware transcoding works again. It refuses to load on any other kernel build. Portfolio checks now run on pull requests. (#1)
