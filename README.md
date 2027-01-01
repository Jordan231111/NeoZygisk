# NeoZygisk for Frida

NeoZygisk provides Zygisk module loading through Zygote injection. The `frida-compat` branch restricts mapping-permission cleanup to the mappings selected by the module's cleanup rules, preserving unrelated mutable mappings used by Frida.

Use the [frida-compat branch](https://github.com/Jordan231111/NeoZygisk/tree/frida-compat) for the ARM64 compatibility-loader build. The commands below run from that branch's checkout.

## Requirements

- Android NDK **30.0.16248370**
- CMake **3.22.1 or later** and Ninja
- Initialized Git submodules
- ADB and an explicitly selected rooted test device for the device regression

## Build the ARM64 loader

```sh
git submodule update --init --recursive
export ANDROID_NDK_ROOT="$HOME/Library/Android/sdk/ndk/30.0.16248370"
./compat/build.sh
```

Set `ANDROID_NDK_ROOT` to the location of that exact NDK on your host. The script checks the revision before building for `arm64-v8a` and Android API 26.

Outputs:

- `libzygisk.so` — ARM64 loader
- `build/compat-release/cleanup_test` — device regression executable

`NEOZYGISK_BUILD_JOBS` controls build parallelism. `NEOZYGISK_COMPAT_VERSION` sets the build label; its default includes the Git revision. Match the loader to the installed NeoZygisk module's interfaces and record its hash before deployment.

The **Frida compatibility loader** workflow builds these outputs and publishes them as GitHub Actions artifacts. Full module ZIPs use the project's Gradle build.

## Device regression

Select a disposable device and run:

```sh
./compat/test.sh "$RE_ANDROID_SERIAL"
```

The regression exercises selected RWX mappings, selected RW mappings, unrelated named RWX mappings, anonymous mappings and data preservation. It runs in its own process and removes its staging directory.

For MuMu, also run the Frida attach/spawn, Java/native hook, fork, background/resume and Gadget lifecycle checks with real SELinux enforcement. The [MuMu Frida guide](https://github.com/Jordan231111/KernelSU-Emulator/blob/main/docs/FRIDA.md) specifies the supported loader identity, runtime versions and qualification commands.

## Module visibility settings

For APatch or KernelSU, use the target application's **Umount modules** setting. For Magisk, configure its DenyList; leave Magisk's separate **Enforce DenyList** option disabled when NeoZygisk owns the namespace handling.

NeoZygisk handles mount visibility through Zygote unmounting where its safety checks permit it, with per-process namespace switching as a fallback. Root authorization and filesystem access permissions remain separate controls. Check the actual target's behavior after changing its visibility settings.

## Development

Keep Frida compatibility changes on `frida-compat`. Validate the cleanup regression and the target application's Frida workflows for each loader revision. Keep upstream source updates separate from deployment and use the corresponding module package for ABI changes.

NeoZygisk is GPL-3.0 licensed. See [LICENSE](LICENSE).
