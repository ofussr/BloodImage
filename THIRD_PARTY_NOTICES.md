# BloodImage dependencies

Blood 0.0.28 supplies the compiler and runtime. The image package is pinned in package.lock to the same upstream release. See https://github.com/anomalyco/blood/tree/v0.0.28 for source. The binary archives include the toolchain license, Unicode license and notices under licenses/Blood. The private engine workspace omits the upstream image test dependency.

The Linux adapter links system libexif, libjpeg-turbo, libpng, libtiff, libheif, giflib, LibRaw, Little CMS, XCB and RandR. Consult the installed Debian copyright files.

Windows archives include dependent DLLs from MSYS2 UCRT64. The package filenames and SHA-256 hashes are in ci/packages.sha256 and in the Windows archives. See https://repo.msys2.org/mingw/ucrt64/ for packages and https://github.com/msys2/MINGW-packages for recipes. Archives include the packaged license directories and supplemental giflib, x264 and x265 notices. Review redistribution and corresponding source requirements for the actual DLL set before publishing binaries.

MinGW-w64, Clang and Wine are build or test tools. Third-party notices apply to the respective components.
