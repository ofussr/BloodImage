<p align="center"><img src="assets/bloodimage.svg" width="104" alt="BloodImage"></p>

# BloodImage

See [API.md](API.md) for an independent Linux build and executable examples.
The low-level decode(bytes) function returns owned source RGBA or None. The high-level load(path, Request {}) API handles file access, orientation and display color. Both paths limit dimensions to 16384 on either axis and 75 million pixels. There is no GUI dependency.

The caller can read metadata spans with metadata, apply the indicated EXIF transform via oriented, iterate pages via directories and page, or keep 16-bit RGB TIFF samples with wide. GIF animation owns its encoded input and yields each composed canvas plus its delay in milliseconds. The DDS backend accepts unsigned BC1–BC5. It uses reference-compatible integer interpolation. Signed normals, texture arrays and cubemaps are excluded.

## Build and test

BloodImage 0.1.0 builds independently with [Blood](https://github.com/anomalyco/blood) 0.0.28. See [API.md](API.md) for Debian 13 dependencies and source examples. Install Git, curl, CA certificates, build-essential, Clang, lld, zip and unzip. For Windows cross-builds also install zstd, gcc-mingw-w64-x86-64 and binutils-mingw-w64-x86-64.

```bash
chmod +x native/link.sh
blood pkg fetch
blood test --engine vm
bash build-engine.sh linux x86-64
bash ci/package.sh linux x86-64
```

Choose `linux` or `windows` and `x86-64` or `x86-64-v3`. Outputs go to `build/releases`. Run v3 only on a compatible CPU and OS. The caller selects the library. Keep the Windows DLLs together. Linux uses system codecs. For a Windows runtime test set WINE_TEST to the absolute path of wine64.

## GitHub Actions

Select **Build BloodImage packages → Run workflow**. Leave source_ref empty for the selected revision or supply a tag or SHA containing the build scripts. Four independent jobs build and test the extracted archives on Debian, using MinGW and Wine for Windows. Each job reports the commit and SHA-256. Artifacts expire after 14 days. Publication is manual.

## Historical measurements
From alpha.2, each archive pairs BloodImage alpha.N with BloodViewer 1.1.0-alpha.(N+1).
Measurements are single Linux x64 runs of the viewer's --check on 14 local originals,
without DISPLAY or BLOODVIEWER_ICC. GNU time measures elapsed seconds and maximum
resident KiB for the full process. File caches may be warm. These are regression
observations, not benchmarks of interactive latency or GPU memory.

### Display pipeline
From alpha.4, a native consumer grants allow_ffi to bloodimage and links the companion
library. Provide bloodimage.Native, std.sys.Fs and std.sys.Clock. Call
`bloodimage.open_image(path,0)` for a display-corrected Decoded value. Check w>0.
The decoder owns the returned RGBA8 buffer until the caller moves it. The lower-level
decode(bytes) API still returns uncorrected pixels. No window toolkit is required.

### Requests
Use load(path, Request {}) for normal playback. page selects a zero-based TIFF
directory. Use mode 1 for a linear RGB inspection or 2 for SilverFast IR.
Modes 4, 8 and 12 select auto white balance, bilinear demosaicing or both.
Unavailable modes yield a zero-width result. Use inspect(bytes) for structural
metadata, heic_details for the HEIC primary item, start_animation and next_frame
for GIF playback. The original is never written.

Run `./test-scan.sh SCAN.dng` on Linux with the development
headers and a SilverFast RGB+IR scan. It builds a small consumer without the UI and
checks the sizes of both views and every IR pixel for opaque, nonconstant gray.

### Transforms in alpha.8
fit computes the scale from dimensions, viewport and quarter turns. fit_pair
keeps the full buffer and returns an optional Lanczos raster and its dimensions.
The reduced buffer is empty if the operation is invalid or unnecessary. rotated
applies a physical clockwise rotation. BloodViewer still rotates textures on the GPU.

### Boundaries
identify checks signatures and returns an empty string for an ambiguous header.
The catalog uses extension_hint to avoid reading every file in a folder. RAW
and HEIC shortcuts still depend on the path. The native companion uses LibRaw,
libheif, Little CMS and other codecs. The bv_* bridge is internal and may change.
