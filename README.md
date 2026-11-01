# NeoZygisk

## Frida compatibility branch

The `frida-compat` branch in [Jordan231111/NeoZygisk](https://github.com/Jordan231111/NeoZygisk/tree/frida-compat) carries a narrow fix on upstream `edfa820` (v2.4, build 298). NeoZygisk's mapping cleanup previously removed write permission from every named RWX page, including Frida's mutable Zymbiote state in a media-library page. Permission changes now apply only to mappings selected by the cleanup's existing path matcher.

Build the ARM64 loader with CMake, Ninja, and the upstream-pinned Android NDK r27c:

```sh
git submodule update --init --recursive
export ANDROID_NDK_ROOT=/path/to/android-ndk-r27c
./compat/build.sh
./compat/test.sh YOUR_ADB_SERIAL
```

`libzygisk.so` is generated locally and excluded from Git. The branch's **Frida compatibility loader** workflow publishes the loader and regression executable as downloadable artifacts. The regression uses the real cleanup function to check selected RWX pages, selected RW pages, unrelated named RWX pages, anonymous pages, and data preservation. It runs in its own process and removes its device staging directory.

The build label includes the current Git revision. Set `NEOZYGISK_COMPAT_VERSION` to reproduce a specific label. This loader-only build is intended for the matching v2.4-298 installation; the upstream Gradle build remains available for complete module packages. Existing MuMu verification covered cold app starts and Frida native/Java/IL2CPP attachment with SELinux enforcing.

Keep `origin` pointed at the Jordan231111 fork and `upstream` at JingMatrix. To maintain the branch without rewriting shared history:

```sh
git fetch upstream
git merge upstream/master
./compat/build.sh
./compat/test.sh YOUR_ADB_SERIAL
git push origin frida-compat
```

When advancing the upstream base, update the base version in `compat/build.sh` and qualify the resulting loader against that installation.

NeoZygisk is a Zygote injection module, implemented via [`ptrace`](https://man7.org/linux/man-pages/man2/ptrace.2.html), that provides Zygisk API support for APatch and KernelSU.
It also functions as a powerful replacement for Magisk's built-in Zygisk.

## Core Principles

NeoZygisk is engineered with four key objectives:

1.  **API Compatibility:** Maintains full API compatibility with [Magisk's built-in Zygisk](https://github.com/topjohnwu/Magisk/tree/master/native/src/core/zygisk). The relevant API designs are mirrored in the source folder [injector](https://github.com/JingMatrix/NeoZygisk/tree/master/loader/src/injector) for reference.
2.  **Minimalist Design:** Focuses on a lean and efficient implementation of the Zygisk API, avoiding feature bloat to ensure stability and performance.
3.  **Trace Cleaning:** Guarantees the complete removal of its injection traces from application processes once all Zygisk modules are unloaded.
4.  **Advanced Stealth:** Employs a sophisticated DenyList to provide granular control over root and module visibility, effectively hiding the traces of your root solution.

## The DenyList Explained

Modern systemless root solutions operate by creating overlay filesystems using [`mount`](https://man7.org/linux/man-pages/man8/mount.8.html) rather than directly modifying system partitions. The DenyList is a core feature designed to hide these modifications by precisely controlling the [mount namespaces](https://man7.org/linux/man-pages/man7/mount_namespaces.7.html) for each application process.

Here is how NeoZygisk manages visibility for different application states:

| Application State | Mount Namespace Visibility | Description & Use Case |
| :--- | :--- | :--- |
| **Granted Root Privileges** | Root Solution Mounts + Module Mounts | For trusted applications that require full root access to function correctly (e.g., advanced file managers). |
| **On DenyList** | Clean, Unmodified Mount Namespace | Provides a pristine environment for applications that perform root detection. The app's root privileges might be revoked, and all traces of root and module mounts are hidden. |

To achieve a clean mount namespace for applications on the DenyList, NeoZygisk employs two distinct strategies: a primary, aggressive approach and a reliable fallback.

1.  **Direct Zygote Unmounting (Primary Strategy)**
    As an experimental feature for bypassing advanced detection, NeoZygisk attempts to unmount all root-related traces directly from the zygote process itself. This cleans the environment *before* an application process is fully specialized, offering a potentially more robust hiding mechanism. To ensure system stability, this operation is only performed after a strict safety check. If a module is providing critical system resources (e.g., an overlay in `/product`), this direct unmount is aborted to prevent a zygote crash.

2.  **Namespace Switching (Fallback Strategy)**
    If the direct unmount strategy is aborted for safety, or if any traces failed to unmount, NeoZygisk reverts to its standard, reliable method. After an app process forks, the `setns` syscall is used to switch it into a cached, completely clean mount namespace, effectively isolating it from all system modifications.

## Configuration

To configure the DenyList for a specific application, use the appropriate setting within your root management app:

*   **For APatch/KernelSU:** Enable the **`Umount modules`** option for your target application.
*   **For Magisk:** Use the **`Configure DenyList`** menu.

> **Important Note for Magisk Users**
>
> The **`Enforce DenyList`** option in Magisk enables Magisk's *own* DenyList implementation. This is separate from NeoZygisk's functionality, is not guaranteed to hide all mount-related traces, and may conflict with NeoZygisk's hiding mechanisms. It is strongly recommended to leave this option disabled and rely solely on NeoZygisk's configuration.
