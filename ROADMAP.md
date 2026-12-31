# BloodImage 0.1.0

## Alpha series

- [x] alpha.1 — separate the original package and native library.
- [x] alpha.2 — identify signatures and collect extension hints.
- [x] alpha.3 — own bounded input and select a decoder.
- [x] alpha.4 — return oriented display pixels through a common entry point.
- [x] alpha.5 — expose metadata and profile inspection.
- [x] alpha.6 — own animation playback and TIFF page selection.
- [x] alpha.7 — support RAW modes and verify scanner planes without the viewer.
- [x] alpha.8 — fit, resample and rotate while preserving full-resolution data.

## Beta validation
- [x] beta.2 — Document the consumer API, check the previous beta and reduce peak memory on the reference set.

- [ ] Confirm native Windows file opening and color with the new viewer.
- [x] Stress large folders, damaged input, repeated page changes and memory lifetime.
- [ ] Review API stability, extension-dependent shortcuts and display-profile ownership.
- [x] Exercise three-page RGB TIFFs in both byte orders with 8- and 16-bit pages.
- [ ] Expand the collection of camera RAW files beyond the two DNGs.
- [x] Prepare standalone sources, a manual four-job workflow and separate binary archives.
- [x] Publish 0.1.0-beta.7 and use its pinned revision in BloodViewer RC.2.
- [x] beta.3 — Move decode, resize, metadata and GIF playback into the baseline BloodImage shared library. Keep window management and texture upload in BloodViewer.
- [x] beta.4 — Build baseline and v3 engines for both platforms. Opt into v3 with BLOODIMAGE_CPU=x86-64-v3 on compatible hosts.
- [x] beta.5 — Choose v3 automatically only with complete CPU and OS support. Resolve the entire ABI before accepting the module and fall back to baseline.
- [x] beta.6 — Remove a redundant startup memory query. Add --engine diagnostics and validate automatic selection, ABI lifetime and recovery.
- [x] beta.7 — Upgrade the compiler and locked packages to Blood 0.0.28.

## 0.1.0
- [x] Reassemble RGB JPEG APP2 ICC fragments in Blood and compare with libjpeg.
- [x] Check baseline and v3 ABI against beta.7 on Linux and Windows.
- [ ] Extend the Blood path for tagged PNG after 16-bit and grayscale parity tests.
