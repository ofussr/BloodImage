# BloodImage 0.1.0

## Standalone Linux consumer

Use Blood 0.0.28 and Debian 13 x86-64 with clang, libexif-dev, libjpeg62-turbo-dev,
libpng-dev, libtiff-dev, libheif-dev, libgif-dev, libraw-dev, liblcms2-dev,
libxcb1-dev and libxcb-randr0-dev. Run the following from the extracted library.

```sh
blood pkg fetch
blood test --engine vm
bash test-api.sh --check-only
bash test-api.sh /path/to/photo.jpg
bash test-scan.sh /path/to/SilverFast.dng
```

The last command needs a SilverFast scan containing both linear RGB and IR.
The scripts create their own workspace with the pinned Blood image package.
No viewer checkout, renderer or display server is needed. For unpacked Debian
development headers add the paths to C_INCLUDE_PATH. Runtime codec libraries
must be available to the system loader.

To develop your own probe run `bash prepare-linux.sh /tmp/my-probe` with an
empty destination. Place main.blood in its probe directory and build there
using `BLOOD_CC="$PWD/../cc" blood build --release`. Keep lib/ in the same
absolute location for this local test. Use test-api.sh as the source example.

## Compatibility target

- Grant allow_ffi for the bloodimage dependency. Provide bloodimage.Native
  and std.sys.Host. Call load(path, Request {}) for the default image.
- The returned Decoded value owns straight RGBA8 pixels in data. The storage
  is exactly w × h × 4 bytes on success. Check w before indexing. A width of
  zero signals an unavailable mode or failed load.
- Use page for zero-based TIFF selection. The mode values 1 and 2 request
  linear RGB and IR. Values 4, 8 and 12 select RAW options. Nonzero mode and
  nonzero page are mutually exclusive.
- fit_pair consumes the data vector. The full vector retains the original.
  The optional small vector has sw × sh pixels or is empty.
- inspect returns spans into the original bytes. Keep those bytes alive.
  GIF advance reuses the supplied vector. Copy its contents before advancing
  if a previous frame must be retained.
- Native display profiles are process state. Select a monitor between batches,
  after joining decode workers. The bv_* symbols are an internal bridge.
  Use the generated ABI 1 header with the matching release. Internal bv_* codec helpers may change.

To check a second version set BLOODIMAGE_SOURCE to its source directory before
running test-api.sh. The compatibility probe covers load and fit_pair. Other
interfaces need their own tests.

## Dynamic ABI 1
Run `bash build-engine.sh linux x86-64` from the source root. Replace linux with windows for MinGW or x86-64 with x86-64-v3 for compatible hosts. Include bloodimage.h from the corresponding archive. Use the generated prototypes. A path is UTF-8 without a trailing zero. Call blood_thread_enter on each calling thread. Keep each handle on its creating thread. Never unload an active runtime.
bv_decode fills eight uint64 values (width, height, pages, milliseconds, animated, fit width, fit height, full byte count). A zero handle means failure. Consume the handle exactly once with bv_pixels, passing separate full and fit RGBA8 buffers, even if discarding with zero-length slices. The fit buffer has four bytes per pixel. Use bv_anim, bv_step and bv_release for playback. Step returns milliseconds or zero at end. Release even after end. See native/exports.in for the complete interface.

The optional third engine.sh argument is x86-64 (default) or x86-64-v3.
The latter writes a separate -v3 library. Legacy native/linux.sh and
native/windows.sh only build the C companion for source consumers.
Use an isolated SDK for these scripts to avoid replacing the complete engine.
