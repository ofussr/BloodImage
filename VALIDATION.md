# BloodImage 0.1.0

RC.1 and 0.1.0 have identical decoder sources. Development used Blood 0.0.28 and Debian 13. Validation uses 35 VM tests and a C consumer that checks invalid metadata lengths, pixel ownership, GIF playback and repeated release of handles. Run the four packaging jobs to reproduce the ABI checks. Windows CLI tests use Wine.

The local comparison reads 14 original files in filename order and hashes the concatenated full RGBA buffers for each Linux CPU variant. Beta.7 and RC.1 agreed. A separate comparison used JPEG with no profile, one APP2 marker, two markers in both orders, duplicated sequence numbers and a missing piece. Incomplete sets delegated to libjpeg. The valid single and split profiles produced identical colors, different from the untagged file. Private photos and profiles are excluded.
