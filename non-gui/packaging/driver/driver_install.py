#!/usr/bin/env python3
# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

"""Download and install the FTDI drivers for the current OS and CPU.

Supported platforms (detected automatically):
  Windows x64    FTDI CDM 2.12.36.4 WHQL driver, installed with pnputil
  Windows ARM64  FTDI CDM 2.12.36.20 ARM64 WHQL driver, installed with pnputil
  Linux x86_64   FTDI D2XX libftd2xx 1.4.33, installed to <prefix>/lib and <prefix>/include
  Linux ARM64    FTDI D2XX libftd2xx 1.4.33 ARMv8, installed to <prefix>/lib and <prefix>/include

The archives come from the Wayback Machine copies of FTDI's releases, the same
URLs third-party/CMakeLists.txt uses for the build.

Typical use:
  Windows (elevated prompt):  python install_ftdi_drivers.py
  Linux:                      sudo python3 install_ftdi_drivers.py --udev-rules
  Any platform, no changes:   python install_ftdi_drivers.py --dry-run

Linux udev rules (--udev-rules):
  Installed to /etc/udev/rules.d/99-QTAC-USB.rules.
  Custom path:  --udev-rules-file /path/to/99-QTAC-USB.rules
  Default:      99-QTAC-USB.rules next to this script or in the current folder,
                else udev-rules/99-QTAC-USB.rules in the current folder, the
                script folder or any parent (e.g. <repo>/udev-rules/).
"""

import argparse
import ctypes
import hashlib
import os
import platform
import re
import shutil
import ssl
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile
from pathlib import Path, PurePosixPath

PACKAGES = {
    ("windows", "x64"): {
        "url": "https://web.archive.org/web/20250820134143/https://ftdichip.com/wp-content/uploads/2023/09/CDM-v2.12.36.4-WHQL-Certified.zip",
        "kind": "windows-cdm",
    },
    ("windows", "arm64"): {
        "url": "https://web.archive.org/web/20250821211500/https://ftdichip.com/wp-content/uploads/2025/03/CDM-v2.12.36.20-for-ARM64-WHQL-Certified.zip",
        "kind": "windows-cdm",
    },
    ("linux", "x64"): {
        "url": "https://web.archive.org/web/20250822044524/https://ftdichip.com/wp-content/uploads/2025/03/libftd2xx-linux-x86_64-1.4.33.tgz",
        "kind": "linux-d2xx",
    },
    ("linux", "arm64"): {
        "url": "https://web.archive.org/web/20250822162832/https://ftdichip.com/wp-content/uploads/2025/03/libftd2xx-linux-arm-v8-1.4.33.tgz",
        "kind": "linux-d2xx",
    },
}

ARCH_ALIASES = {
    "amd64": "x64", "x86_64": "x64", "x64": "x64",
    "arm64": "arm64", "aarch64": "arm64", "armv8": "arm64",
}

# Linux D2XX archive contents
SHARED_LIB_PATTERNS = ("libftd2xx.so.*", "libftd2xx.so")
STATIC_LIB_NAME = "libftd2xx-static.a"
INSTALLED_STATIC_LIB_NAME = "libftd2xx.a"
SHARED_LIB_LINK_NAME = "libftd2xx.so"
HEADER_NAMES = ("ftd2xx.h", "WinTypes.h")

DOWNLOAD_ATTEMPTS = 3
DOWNLOAD_TIMEOUT_S = 300
RETRY_DELAY_S = 5

# IMAGE_FILE_MACHINE_* values returned by IsWow64Process2
WINDOWS_MACHINE_TYPES = {0x8664: "x64", 0xAA64: "arm64", 0x014C: "x86"}

UDEV_RULES_NAME = "99-QTAC-USB.rules"
UDEV_RULES_DIR = Path("/etc/udev/rules.d")


class InstallError(Exception):
    pass


def log(message):
    print(f"[ftdi-install] {message}", flush=True)


def run(command, dry_run, check=True):
    log("$ " + " ".join(str(part) for part in command))
    if dry_run:
        return
    subprocess.run([str(part) for part in command], check=check)


# ----------------------------------------------------------------------------
# Platform detection
# ----------------------------------------------------------------------------

def detect_os():
    if sys.platform.startswith("win"):
        return "windows"
    if sys.platform.startswith("linux"):
        return "linux"
    raise InstallError(f"unsupported operating system: {sys.platform}")


def windows_native_arch():
    try:
        kernel32 = ctypes.windll.kernel32
        process_machine = ctypes.c_ushort(0)
        native_machine = ctypes.c_ushort(0)
        if kernel32.IsWow64Process2(kernel32.GetCurrentProcess(),
                                    ctypes.byref(process_machine),
                                    ctypes.byref(native_machine)):
            arch = WINDOWS_MACHINE_TYPES.get(native_machine.value)
            if arch:
                return arch
    except (AttributeError, OSError):
        pass

    value = os.environ.get("PROCESSOR_ARCHITEW6432") or os.environ.get("PROCESSOR_ARCHITECTURE", "")
    return ARCH_ALIASES.get(value.lower(), value.lower())


def detect_arch(os_name):
    if os_name == "windows":
        return windows_native_arch()
    machine = platform.machine().lower()
    return ARCH_ALIASES.get(machine, machine)


def is_admin(os_name):
    if os_name == "windows":
        try:
            return bool(ctypes.windll.shell32.IsUserAnAdmin())
        except (AttributeError, OSError):
            return False
    return os.geteuid() == 0


# ----------------------------------------------------------------------------
# Download and extract
# ----------------------------------------------------------------------------

WAYBACK_SNAPSHOT = re.compile(r"^(https?://web\.archive\.org/web/\d+)(/)")


def raw_wayback_url(url):
    return WAYBACK_SNAPSHOT.sub(r"\1id_\2", url, count=1)


def check_download_url(url):
    parts = urllib.parse.urlsplit(url)
    if parts.scheme.lower() != "https" or not parts.netloc:
        raise InstallError(f"only https:// download URLs are allowed, got: {url}\n"
                           "To use a local file, pass it with --archive <file>.")


class HttpsOnlyRedirectHandler(urllib.request.HTTPRedirectHandler):
    """Follow redirects only when they stay on https://."""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if urllib.parse.urlsplit(newurl).scheme.lower() != "https":
            raise urllib.error.HTTPError(newurl, code,
                                         f"refusing redirect to non-https URL: {newurl}",
                                         headers, fp)
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def https_opener():
    opener = urllib.request.OpenerDirector()
    for handler in (urllib.request.ProxyHandler(),  # honours HTTPS_PROXY
                    urllib.request.HTTPSHandler(context=ssl.create_default_context()),
                    HttpsOnlyRedirectHandler(),
                    urllib.request.HTTPDefaultErrorHandler(),
                    urllib.request.HTTPErrorProcessor(),
                    urllib.request.UnknownHandler()):
        opener.add_handler(handler)
    return opener


def download(url, destination):
    url = raw_wayback_url(url)
    check_download_url(url)
    request = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    opener = https_opener()
    last_error = None

    for attempt in range(1, DOWNLOAD_ATTEMPTS + 1):
        log(f"Downloading (attempt {attempt}/{DOWNLOAD_ATTEMPTS}): {url}")
        try:
            with opener.open(request, timeout=DOWNLOAD_TIMEOUT_S) as response:
                content_type = response.headers.get("Content-Type", "")
                if "text/html" in content_type.lower():
                    raise InstallError(f"server returned a web page ({content_type}) instead of the archive")
                with open(destination, "wb") as output:
                    shutil.copyfileobj(response, output)
            if destination.stat().st_size == 0:
                raise InstallError("downloaded file is empty")
            return
        except (urllib.error.URLError, OSError, InstallError) as error:
            last_error = error
            log(f"Download failed: {error}")
            destination.unlink(missing_ok=True)
            if attempt < DOWNLOAD_ATTEMPTS:
                time.sleep(RETRY_DELAY_S)

    raise InstallError(
        f"could not download the FTDI archive after {DOWNLOAD_ATTEMPTS} attempts: {last_error}\n"
        "If you are behind a proxy, set HTTPS_PROXY. Otherwise download the file in a browser "
        "and pass it with --archive <file>."
    )


def verify_sha256(path, expected):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest.lower() != expected.lower():
        raise InstallError(f"SHA-256 mismatch for {path.name}: expected {expected}, got {digest}")
    log(f"SHA-256 OK: {digest}")


def check_member_path(root, name):
    target = (root / name).resolve()
    if target != root and root not in target.parents:
        raise InstallError(f"unsafe path in archive: {name}")
    return target


def extract_tar(archive, root):
    with tarfile.open(archive, "r:*") as tar:
        members = tar.getmembers()
        if not members:
            raise InstallError(f"{archive.name} is empty")
        
        for member in members:
            check_member_path(root, member.name)

        for member in members:
            target = check_member_path(root, member.name)
            if target == root:
                continue
            if member.isdir():
                target.mkdir(parents=True, exist_ok=True)
            elif member.isfile():
                source = tar.extractfile(member)
                if source is None:
                    raise InstallError(f"cannot read {member.name} from {archive.name}")
                target.parent.mkdir(parents=True, exist_ok=True)
                with source, open(target, "wb") as output:
                    shutil.copyfileobj(source, output)
                os.chmod(target, (member.mode & 0o755) | 0o600)
            else:
                log(f"Skipping link/special archive entry: {member.name}")


def extract(archive, destination):
    """Extract a .zip or .tgz, refusing entries that would escape destination."""
    root = destination.resolve()

    if zipfile.is_zipfile(archive):
        with zipfile.ZipFile(archive) as zip_file:
            names = zip_file.namelist()
            if not names:
                raise InstallError(f"{archive.name} is empty")
            for name in names:
                check_member_path(root, PurePosixPath(name))
            zip_file.extractall(destination)
        return

    if tarfile.is_tarfile(archive):
        extract_tar(archive, root)
        return

    raise InstallError(f"{archive.name} is not a valid zip or tar archive (corrupt download?)")


def find_files(root, pattern):
    return sorted(p for p in root.rglob(pattern) if p.is_file() and not p.is_symlink())


def archive_listing(root, limit=40):
    entries = sorted(str(p.relative_to(root)) for p in root.rglob("*") if not p.is_dir())
    shown = "\n  ".join(entries[:limit])
    more = f"\n  ... ({len(entries) - limit} more)" if len(entries) > limit else ""
    return f"Archive contents:\n  {shown}{more}"


def find_one(root, pattern):
    matches = find_files(root, pattern)
    if not matches:
        raise InstallError(f"'{pattern}' not found in the FTDI archive\n{archive_listing(root)}")
    return matches[0]


def find_shared_lib(root):
    """Return the real libftd2xx shared library file, following symlinks, or None."""
    for pattern in SHARED_LIB_PATTERNS:
        for candidate in sorted(root.rglob(pattern)):
            if candidate.is_file():  # is_file() follows symlinks
                return candidate.resolve()
    return None


# ----------------------------------------------------------------------------
# Windows
# ----------------------------------------------------------------------------

def pnputil_path():
    # A 32-bit Python is redirected away from the 64-bit System32; Sysnative
    # reaches the real one.
    windir = Path(os.environ.get("SystemRoot", r"C:\Windows"))
    for folder in ("Sysnative", "System32"):
        candidate = windir / folder / "pnputil.exe"
        if candidate.is_file():
            return candidate
    return Path("pnputil.exe")


# Both FTDI driver packages must be present: the bus driver (ftdibus) and the
# virtual COM port driver (ftdiport / ftser2k.sys).
WINDOWS_DRIVER_INFS = ("ftdibus.inf", "ftdiport.inf")
WINDOWS_DRIVER_SYS = ("ftdibus.sys", "ftser2k.sys")


def installed_windows_driver():
    """Return a description of the installed FTDI drivers, or None.
    """
    try:
        result = subprocess.run([str(pnputil_path()), "/enum-drivers"],
                                capture_output=True, text=True, errors="replace")
    except OSError:
        result = None

    if result is not None and result.returncode == 0:
        output = result.stdout.lower()
        missing = [inf for inf in WINDOWS_DRIVER_INFS if inf not in output]
        if missing:
            log(f"FTDI driver package(s) not in the driver store: {', '.join(missing)}")
            return None
        return " and ".join(WINDOWS_DRIVER_INFS) + " in the Windows driver store"

    # Fallback: pnputil unavailable, check the driver binaries.
    windir = Path(os.environ.get("SystemRoot", r"C:\Windows"))
    for folder in ("Sysnative", "System32"):
        drivers_dir = windir / folder / "drivers"
        if all((drivers_dir / name).is_file() for name in WINDOWS_DRIVER_SYS):
            return " and ".join(str(drivers_dir / name) for name in WINDOWS_DRIVER_SYS)
    log(f"FTDI driver file(s) not found: {', '.join(WINDOWS_DRIVER_SYS)}")
    return None


def install_windows(extract_dir, dry_run):
    infs = sorted(p for p in extract_dir.rglob("*") if p.is_file() and p.suffix.lower() == ".inf")
    if not infs:
        raise InstallError("no .inf driver files found in the FTDI archive")

    pnputil = pnputil_path()
    for inf in infs:
        log(f"Driver: {inf.relative_to(extract_dir)}")
        run([pnputil, "/add-driver", inf, "/install"], dry_run)


# ----------------------------------------------------------------------------
# Linux
# ----------------------------------------------------------------------------

def find_udev_rules(explicit_path):
    """Locate the udev rules file without assuming where this script lives.
    """
    if explicit_path is not None:
        if not explicit_path.is_file():
            raise InstallError(f"udev rules file not found: {explicit_path}")
        return explicit_path

    script_dir = Path(__file__).resolve().parent
    candidates = [script_dir / UDEV_RULES_NAME, Path.cwd() / UDEV_RULES_NAME,
                  Path.cwd() / "udev-rules" / UDEV_RULES_NAME]
    # Walk up from the script (packaging/ -> repo root) as far as folders exist.
    for folder in [script_dir, *script_dir.parents]:
        candidates.append(folder / "udev-rules" / UDEV_RULES_NAME)

    for candidate in candidates:
        if candidate.is_file():
            return candidate

    raise InstallError(
        f"{UDEV_RULES_NAME} not found next to the script or in a udev-rules folder. "
        "Pass its location with --udev-rules-file <path>.")


def install_file(source, destination, mode, dry_run):
    log(f"Install {source.name} -> {destination} (mode {oct(mode)})")
    if dry_run:
        return
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, destination)
    os.chmod(destination, mode)


def installed_linux_d2xx(prefix):
    """Return the installed libftd2xx location, or None.
    """
    required = [prefix / "lib" / INSTALLED_STATIC_LIB_NAME] + \
               [prefix / "include" / name for name in HEADER_NAMES]
    if all(path.is_file() for path in required):
        return str(prefix / "lib" / INSTALLED_STATIC_LIB_NAME)
    return None


def linux_post_install(udev_rules, unload_ftdi_sio, dry_run, udev_rules_file=None):
    """Steps that also run when libftd2xx is already installed."""
    if udev_rules:
        rules_file = find_udev_rules(udev_rules_file)
        install_file(rules_file, UDEV_RULES_DIR / UDEV_RULES_NAME, 0o644, dry_run)
        if shutil.which("udevadm") or dry_run:
            run(["udevadm", "control", "--reload-rules"], dry_run)
            run(["udevadm", "trigger"], dry_run)
        else:
            log("udevadm not found; reconnect the devices or reboot to apply the rules.")

    if unload_ftdi_sio:
        # D2XX cannot open a device the kernel ftdi_sio driver has claimed.
        for module in ("ftdi_sio", "usbserial"):
            run(["modprobe", "-r", module], dry_run, check=False)


def install_linux(extract_dir, prefix, udev_rules, unload_ftdi_sio, dry_run, udev_rules_file=None):
    shared = find_shared_lib(extract_dir)
    static = find_one(extract_dir, STATIC_LIB_NAME)
    headers = [find_one(extract_dir, name) for name in HEADER_NAMES]

    lib_dir = prefix / "lib"
    include_dir = prefix / "include"

    if shared is None:
        # TAC links libftd2xx statically (third-party/CMakeLists.txt), so the
        # shared library is optional.
        log("WARNING: no libftd2xx shared library in the archive; "
            "installing the static library and headers only.")
    else:
        shared_target = lib_dir / shared.name
        install_file(shared, shared_target, 0o755, dry_run)

        if shared.name != SHARED_LIB_LINK_NAME:
            link = lib_dir / SHARED_LIB_LINK_NAME
            log(f"Symlink {link} -> {shared_target.name}")
            if not dry_run:
                if link.is_symlink() or link.exists():
                    link.unlink()
                link.symlink_to(shared_target.name)

    install_file(static, lib_dir / INSTALLED_STATIC_LIB_NAME, 0o644, dry_run)
    for header in headers:
        install_file(header, include_dir / header.name, 0o644, dry_run)

    if shutil.which("ldconfig") or dry_run:
        run(["ldconfig"], dry_run)
    else:
        log("ldconfig not found; run it manually so the loader finds libftd2xx.")

    linux_post_install(udev_rules, unload_ftdi_sio, dry_run, udev_rules_file)


# ----------------------------------------------------------------------------
# Main
# ----------------------------------------------------------------------------

def parse_args():
    parser = argparse.ArgumentParser(
        description="Download and install the FTDI drivers for this OS and CPU.")
    parser.add_argument("--url", help="archive URL to use instead of the detected default")
    parser.add_argument("--archive", type=Path, help="use an already downloaded .zip/.tgz instead of downloading")
    parser.add_argument("--sha256", help="expected SHA-256 of the archive")
    parser.add_argument("--arch", choices=("x64", "arm64"), help="override the detected CPU architecture")
    parser.add_argument("--prefix", type=Path, default=Path("/usr/local"),
                        help="Linux install prefix (default: /usr/local)")
    parser.add_argument("--udev-rules", action="store_true",
                        help=f"Linux: also install {UDEV_RULES_NAME}")
    parser.add_argument("--udev-rules-file", type=Path,
                        help=f"Linux: path to {UDEV_RULES_NAME} (default: searched next to the "
                             "script, in the current folder, or in a udev-rules/ folder)")
    parser.add_argument("--unload-ftdi-sio", action="store_true",
                        help="Linux: unload the ftdi_sio kernel driver so D2XX can open devices")
    parser.add_argument("--dry-run", action="store_true",
                        help="download and check the archive, but change nothing")
    parser.add_argument("--force", action="store_true",
                        help="reinstall even if the FTDI driver is already installed")
    return parser.parse_args()


def main():
    args = parse_args()

    try:
        os_name = detect_os()
        arch = args.arch or detect_arch(os_name)
        log(f"Detected platform: {os_name} {arch}")

        package = PACKAGES.get((os_name, arch))
        if package is None and os_name == "linux":
            package = {"url": None, "kind": "linux-d2xx"}
        if package is None:
            raise InstallError(f"no FTDI package is defined for {os_name} {arch}")

        url = args.url or package["url"]
        if url is None and args.archive is None:
            raise InstallError(
                f"no default FTDI download is set for {os_name} {arch}. "
                "Get the matching libftd2xx archive from ftdichip.com and pass --url or --archive.")

        # Skip the download and install when the driver is already present.
        if not args.force:
            if package["kind"] == "windows-cdm":
                installed = installed_windows_driver()
            else:
                installed = installed_linux_d2xx(args.prefix)

            if installed:
                log(f"FTDI driver already installed ({installed}); skipping. Use --force to reinstall.")
                if package["kind"] == "linux-d2xx" and (args.udev_rules or args.unload_ftdi_sio):
                    if not args.dry_run and not is_admin(os_name):
                        raise InstallError("installing udev rules needs root rights; re-run with sudo")
                    linux_post_install(args.udev_rules, args.unload_ftdi_sio,
                                       args.dry_run, args.udev_rules_file)
                return 0

        if not args.dry_run and not is_admin(os_name):
            hint = "an elevated (Run as administrator) prompt" if os_name == "windows" else "sudo"
            raise InstallError(f"installing drivers needs administrator rights; re-run from {hint}")

        with tempfile.TemporaryDirectory(prefix="ftdi-install-") as temp:
            temp_dir = Path(temp)

            if args.archive:
                archive = args.archive.resolve()
                if not archive.is_file() or archive.stat().st_size == 0:
                    raise InstallError(f"archive not found or empty: {archive}")
            else:
                archive = temp_dir / PurePosixPath(url).name
                download(url, archive)

            log(f"Archive: {archive.name} ({archive.stat().st_size} bytes)")
            if args.sha256:
                verify_sha256(archive, args.sha256)

            extract_dir = temp_dir / "extract"
            extract_dir.mkdir()
            extract(archive, extract_dir)

            if package["kind"] == "windows-cdm":
                install_windows(extract_dir, args.dry_run)
            else:
                install_linux(extract_dir, args.prefix, args.udev_rules,
                              args.unload_ftdi_sio, args.dry_run, args.udev_rules_file)

        if args.dry_run:
            log("Dry run finished; nothing was installed.")
        else:
            log("FTDI drivers installed. Reconnect any FTDI devices.")
        return 0

    except InstallError as error:
        log(f"ERROR: {error}")
        return 1
    except subprocess.CalledProcessError as error:
        log(f"ERROR: command failed with exit code {error.returncode}: "
            f"{' '.join(str(part) for part in error.cmd)}")
        return 1


if __name__ == "__main__":
    sys.exit(main())