# ARM32 host bootstrap

Run `sh native/arm32-host/build.sh [output-directory]` with `NDK` or `ANDROID_NDK_HOME` set.

This currently builds only the source-backed JNI helper and `dhdrun` wrapper for `armeabi-v7a`. It does not yet build the QEMU user emulator, legacy binder daemon, or GL host services; therefore it is not a complete bootable ARM32 runtime and must not be packaged as one.
