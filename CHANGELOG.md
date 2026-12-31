# Changelog

## 0.1.0

- First stable standalone release. Same decoder logic as RC.1. ABI 1 and generated header unchanged from beta.7.

## 0.1.0-rc.1

- Read RGB JPEG ICC segments directly in Blood. Preserve native compatibility for other component layouts and inconsistent headers.
- Test reordered APP2 fragments, invalid numbering, truncated headers and untagged RGB. Keep dynamic ABI 1.

## 0.1.0-beta.7

- Add standalone builds, header checks and four manual CI jobs for Linux and Windows.
- Include an original SVG mark and PNG icon.
- Upgrade the compiler and locked packages to Blood 0.0.28.

## 0.1.0-beta.6

- Remove a redundant startup memory query. Add --engine diagnostics and validate automatic selection, ABI lifetime and recovery.

## 0.1.0-beta.5

- Choose v3 automatically only with complete CPU and OS support. Resolve the entire ABI before accepting the module and fall back to baseline.

## 0.1.0-beta.4

- Build baseline and v3 engines for both platforms. Opt into v3 with BLOODIMAGE_CPU=x86-64-v3 on compatible hosts.

## 0.1.0-beta.3

- Move decode, resize, metadata and GIF playback into the baseline BloodImage shared library. Keep window management and texture upload in BloodViewer.

## 0.1.0-beta.2

- Add independent Linux workspace preparation and an API compatibility probe.
- Release LibRaw sensor storage before display conversion, shorten the encoded scan lifetime and reuse the caller GIF canvas.
- Run 33 unit tests and 14 reference comparisons. See API.md for the tested interface.
## 0.1.0-beta.1

- Reuse the owned TIFF buffer on page changes. Validate the directory chain once before redirecting the private header. The public page helper still preserves borrowed input.
- Mark Request as Copy. Add big-endian and truncated-directory cases. 32 library tests passed.

## 0.1.0-alpha.8

- Share scaling, Lanczos fit and quarter turns. Preserve the full raster and GPU display rotation.
- Linux x64 · 31 VM tests · 14/14 identical RGBA and dimensions · 10 decoder comparisons · X11 smoke passed · 3.26 s · 607640 KiB peak RSS

## 0.1.0-alpha.7

- Expose load with page and RAW options. Verify linear and infrared planes on a 5500 x 3819 SilverFast file without the viewer.
- Linux x64 · 29 VM tests · 14/14 identical RGBA and dimensions · 10 decoder comparisons · X11 smoke passed · 3.27 s · 607576 KiB peak RSS

## 0.1.0-alpha.6

- Move GIF playback and TIFF page selection into the library and retain animation flags in the viewer cache.
- Linux x64 · 28 VM tests · 14/14 identical RGBA and dimensions · 10 decoder comparisons · X11 smoke passed · 3.30 s · 607552 KiB peak RSS

## 0.1.0-alpha.5

- Collect EXIF metadata, ICC status, TIFF and JPEG geometry and DNG details in Inspection. Match --info on all 14 files.
- Linux x64 · 26 VM tests · 14/14 identical RGBA and dimensions · 10 decoder comparisons · X11 smoke passed · 3.20 s · 607440 KiB peak RSS

## 0.1.0-alpha.4

- Expose open_image and Decoded and move native decoding calls into BloodImage.
- Linux x64 · 25 VM tests · 14/14 identical RGBA and dimensions · 10 decoder comparisons · X11 smoke passed · 3.27 s · 607248 KiB peak RSS

## 0.1.0-alpha.3

- Own bounded file input and decoder routing, preserving direct native reads for camera files.
- Linux x64 · 24 VM tests · 14/14 identical RGBA and dimensions · 10 decoder comparisons · X11 smoke passed · 3.27 s · 607476 KiB peak RSS

## 0.1.0-alpha.2

- Identify image signatures before dispatch and centralize extension hints.
- Linux x64 · 23 VM tests · 14/14 identical RGBA and dimensions · 10 decoder comparisons · X11 smoke passed · 3.38 s · 607768 KiB peak RSS

## 0.1.0-alpha.1

- Extract the Blood package from BloodViewer 1.0.0.
- Build the existing native decoder and color code separately on Linux and Windows. Keep the original FFI names for incremental migration.
- Verify the resulting RGBA bytes in BloodViewer against 1.0.0 on 14 files.
