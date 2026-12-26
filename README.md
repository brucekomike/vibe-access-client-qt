# Vibe Access: Qt client

Qt 6 + C++17 + CMake client with a Qt Quick (Basic style) UI for Windows, macOS, and Linux.
Implements protocol.md sections 1-9 from `vibe-access-docs/protocol.md`.

## Build status

- **macOS arm64, Qt 6.12.0 (Homebrew), AppleClang, OpenSSL 4.1: builds and tests pass.**
- **Windows x64, Qt 6.8.3 (msvc2022_64), MSVC 2022 BuildTools (14.44), OpenSSL 3.0.16: builds and tests pass.**
- Compiles and links: `vibe_core`, `vibe-access` (QML module `VibeAccess`), 8 test executables.
- `ctest`: 8/8 pass (semver, brand, catalog, ed25519, oss, installer, downloadoptions, applocale). On Windows, CMake prepends Qt and OpenSSL `bin/` directories to `PATH` for tests via `ENVIRONMENT_MODIFICATION`.
- The app was launched offscreen (`QT_QPA_PLATFORM=offscreen`) for 6 s with no QML warnings.
- **UNVERIFIED:** Linux (libsecret, `tar`) path is written but has not been compiled. The macOS Keychain path is compiled but has not run against a real Keychain.
- **UNVERIFIED:** Interactive UI behavior and end-to-end sign-in, index, and install against a live account service.

## Layout

```
CMakeLists.txt
resources/logo.svg               bundled fallback logo (qrc:/logo.svg)
src/core/                        no QML; unit-testable (library vibe_core)
  semver.*                       SemVer 2.0 precedence
  brand.*                        BrandDocument (section 8), #RRGGBB validation, http(s) asset URLs only
  catalog.*                      signed index parse (section 2), schemaVersion 1 only
  http.*                         HttpTransport interface + QtHttpTransport (QNetworkAccessManager)
  accountclient.*                login, storage renewal, index (If-None-Match), logout; error codes (4.5)
  indexverifier.*                Ed25519 via OpenSSL 3 EVP; bundled trust list
  ossv1.*                        OSS V1 signing (HMAC-SHA1 StringToSign), x-oss-security-token
  receipts.*                     section 7 receipts under AppDataLocation/receipts
  installer.*                    download, size + SHA-256 check, per-kind install, receipt
  secretstore.*                  one SecretStore interface; #ifdef Windows / macOS / Linux
src/app/                         controller + model exposed to QML
  appcontroller.*                session, brand, index cache, refresh timer (6 h), install flow
  catalogmodel.*                 QAbstractListModel: install / update / none / unavailable
  qml/                           Main, SignInPage, CatalogPage, SettingsPage
tests/                           QtTest; one executable per topic
```

## Build

```sh
cmake -S qt -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/<platform>
cmake --build build
ctest --test-dir build --output-on-failure
```

Options: `-DVIBE_BOOTSTRAP_URL_DEFAULT=https://...` sets the bootstrap URL baked into the build.
At runtime, the URL is taken from the user override (QSettings `bootstrapOverride`), then the
`VIBE_BOOTSTRAP_URL` environment variable, then the build default.

Linux needs `libsecret-1-dev` (pkg-config `libsecret-1`). Packaging: use `windeployqt`,
`macdeployqt`, or `linuxdeploy` on the install tree; the CMake install rules only place the binary.

### Windows self-contained packaging

End users do not need Qt, OpenSSL, or the VC++ Redistributable installed:

```powershell
# 1. Assemble self-contained dist-windows/ (Qt 6 + QML + OpenSSL 3 + VC143 CRT)
.\packaging\windows\deploy-bundle.ps1

# 2. Build both standard (system/per-user) and portable (no registry/shortcuts) installers
.\packaging\windows\build-installer.ps1 -Mode both -AppName "Qing Access" -AppPublisher "Qing Audio" -AppURL "https://github.com/Qing-Audio"

# 3. Build single-file installation-free monolithic launcher EXE
.\packaging\windows\build-portable-exe.ps1 -AppName "Qing Access" -AppPublisher "Qing Audio" -AppURL "https://github.com/Qing-Audio"
```

Outputs in `dist-installer/`:
- `*-Setup.exe` — standard installer (`Program Files` or per-user, Start Menu & uninstaller).
- `*-Portable-Setup.exe` — custom-folder portable installer (no registry uninstall key or shortcuts).
- `*-Portable.exe` — single-file installation-free launcher (LZMA2-compressed bundle cached per version under `%LOCALAPPDATA%`).

## Security notes

- Session token and storage credentials live only in the OS store: Credential Manager,
  Keychain (`com.vibeaccess.client`), or the Secret Service via libsecret. QSettings holds only the
  bootstrap override and the last signed-in email.
- Secrets and tokens are not logged. Errors shown to users are mapped from protocol codes.
- Index signatures are verified before parsing. Bad signatures keep the previous verified catalog.
  The catalog cache is re-verified on load and is deleted on sign-out.
- Artifacts are checked for size and SHA-256 before any installer runs.
- Installers run without elevation: macOS unzips into `~/Applications`, Windows uses
  `msiexec /i ... /qn ALLUSERS= MSIINSTALLPERUSER=1`, Linux extracts into `~/.local/share/VibeAccess/<id>`.
- Auto-downgrade is never performed (SemVer compare).

## Remaining work

1. **Trust list is empty** (`IndexVerifier::bundledTrustedKeys()`). Until release public keys are
   provisioned, no index verifies and the catalog stays unavailable. This is intentional.
2. **Storage providers:** only `aliyun-oss` is wired. Provider `s3` needs AWS SigV4 (protocol section 5).
3. **Storage renewal on OSS errors** (`InvalidAccessKeyId`, `SecurityTokenExpired`, `AccessDenied`) is not
   implemented. Renewal is time-based (80% of lifetime) only.
4. **Installs block the UI thread** (`QProcess::waitForFinished`). Move `installPackage` to a worker thread.
5. **Brand assets** are loaded by QML directly from their URLs and fall back to `qrc:/logo.svg`. There is
   no local cache yet (protocol section 8 says to cache).
6. **Transport security:** the account URL is not enforced to be `https`. Add a check (allow `http` only for localhost).
7. **Password handling:** the password passes through a QML string, which cannot be wiped.
8. **Uninstall** (section 6.6) is not implemented. Receipts can be removed but platform removal is missing.
9. Windows and Linux paths need a compile and run on those platforms.
10. End-to-end test against a running account service and manager-built index.
11. No code signing or notarization configuration yet.
12. `brand.json` default bootstrap URL is still the placeholder `https://cdn.example.com/...`.
