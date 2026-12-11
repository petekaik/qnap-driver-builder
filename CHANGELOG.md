# Changelog

## Unreleased

- `drivers/i915-ebfix`: a kprobe module that stops the i915 invalid free which crashed hardware transcoding on the J1900 NAS (QTS 5.10.60). It refuses to load on any other kernel build. (#1)
- CI: the shared Portfolio checks run on every pull request. (#1)
