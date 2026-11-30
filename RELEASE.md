# Release Checklist

This is the operational checklist for a KR16 release. The code paths are
implemented; the steps marked **secret** need repository or local credentials
that are not stored in the repository.

## 1. Verify the tree

```text
cmake --preset windows-ninja-release
cmake --build --preset windows-ninja-release
ctest --preset windows-ninja-release

cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug
```

Both suites must pass. The Windows suite includes the installer cycle, the
embedded-resource consistency test, the resource-manifest hash check, and the
linker tests.

## 2. Check resources

```text
pwsh -NoProfile -File scripts/bootstrap-check.ps1
```

The embedded runtime is checked in. `tests/unit/test_resources.cpp` fails if
`src/resources/embedded_libc.cpp` differs from `resources/libc.s`,
`resources/fileio.c`, or `include/kr16/systemservices.h`.

## 3. Package Windows

```text
pwsh -NoProfile -File scripts/package.ps1
```

This writes `dist/kr16-1.0.0-windows-x64.zip` with `install.ps1` and
`uninstall.ps1`. With the same `SOURCE_DATE_EPOCH`, the zip is byte-identical
across runs.

Verify the installer from the extracted zip:

```text
powershell -ExecutionPolicy Bypass -File install.ps1 -InstallDir C:\temp\kr16 -NoPath -NoShortcut
C:\temp\kr16\bin\kr16.exe version
powershell -ExecutionPolicy Bypass -File C:\temp\kr16\uninstall.ps1 -InstallDir C:\temp\kr16
```

## 4. Package Linux

```text
bash packaging/linux/package-appimage.sh
```

The AppImage installs `libc.s`, `fileio.c`, and `systemservices.h` under
`usr/share/kr16`, so `kr16 build` works without an external resource tree.
`SOURCE_DATE_EPOCH` defaults to the latest commit time.

The ARM64 AppImage is built on the ARM64 host with the same script.

## 5. Code signing — **secret**

Signing reads the certificate from the environment; nothing is stored in the
repository:

```text
KR16_SIGN_CERT       path to a .pfx
KR16_SIGN_PASSWORD   optional, for a protected PFX
```

`scripts/package.ps1` calls `signtool` before building the zip. Without a
certificate the build is unsigned but still succeeds.

For a local signed package:

```text
$env:KR16_SIGN_CERT = "C:\keys\kr16.pfx"
$env:KR16_SIGN_PASSWORD = "..."
pwsh -NoProfile -File scripts/package.ps1
```

## 6. Marketplace publishing — **secret**

Publishing reads `VSCE_PAT` from the environment; nothing is stored in the
repository. The extension publisher (`kr16`) must exist on the marketplace and
the token must be allowed to publish it.

Package the extension with the manifest version from `vscode/package.json`:

```text
cd vscode
npx --yes @vscode/vsce package --no-dependencies -o kr16-debug-1.2.0.vsix
```

`scripts/package.ps1` copies a VSIX into the Windows zip only when
`vscode/kr16-debug-<product version>.vsix` exists; with the extension at 1.2.0
that name does not match, so upload the VSIX as a release asset.

## 7. Publish the GitHub release

Assemble the release on the machines that own each artifact, then upload:

- `kr16.exe`
- `kr16-1.0.0-windows-x64.zip`
- `KR16-x86_64.AppImage`
- `KR16-aarch64.AppImage`
- `kr16-debug.vsix`
- `SHA256SUMS`

Before tagging, confirm the intended versions in `CMakeLists.txt`,
`vscode/package.json`, and `RELEASE_NOTES-1.0.0.md`, and that the artifact
filenames match the package scripts.

## What still needs a human

- provisioning the signing certificate
- provisioning `VSCE_PAT` and confirming the marketplace publisher
- assembling the release and checking the published assets

