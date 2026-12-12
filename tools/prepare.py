"""Recover the pinned art, music, and map data from a Ghostline 1.2 ZIP."""
import argparse
import hashlib
import os
from pathlib import Path
import ssl
import sys
import tempfile
import urllib.request
import zipfile

URL = ("https://github.com/jonasnkb/breakwater-ghostline/releases/"
       "download/v1.2.0/Breakwater-Ghostline-Brick.zip")
MEMBER = "Ports/Ghostline/ghostline_libretro.so"
OFFSET = 79_760
SIZE = 135_414_032
SHA256 = "4c5b7b9a07d7f4ac1f92eaf58cdb83d08b146cc35ef269dd3034b9ad2548bcde"
OUT = Path(__file__).resolve().parents[1] / "build" / "assets.bin"
CHUNK = 1024 * 1024


def download_context():
    context = ssl.create_default_context()
    # Some macOS Python installations ship without a populated CA store.
    # Keep certificate and hostname checks enabled and respect user overrides.
    if (sys.platform == "darwin" and not context.cert_store_stats()["x509_ca"]
            and "SSL_CERT_FILE" not in os.environ and "SSL_CERT_DIR" not in os.environ
            and Path("/etc/ssl/cert.pem").is_file()):
        context.load_verify_locations(cafile="/etc/ssl/cert.pem")
    return context


def digest(stream, dest=None):
    checksum = hashlib.sha256()
    remaining = SIZE
    while remaining:
        block = stream.read(min(CHUNK, remaining))
        if not block:
            raise ValueError("Unexpected end of packed data")
        checksum.update(block)
        if dest is not None:
            dest.write(block)
        remaining -= len(block)
    return checksum.hexdigest()


def extract(archive):
    # Stream one fixed range into a temporary file. No archive member is
    # installed, loaded as a library or executed by the build.
    with zipfile.ZipFile(archive) as release:
        with release.open(MEMBER) as core:
            if core.read(4) != b"\x7fELF":
                raise ValueError("Expected the Ghostline Brick core")
            core.seek(OFFSET)
            with tempfile.TemporaryDirectory(dir=OUT.parent) as temp:
                tmp = Path(temp) / "assets.bin"
                with tmp.open("wb") as data:
                    if digest(core, data) != SHA256:
                        raise ValueError("Data checksum mismatch. Use the v1.2.0 Brick ZIP.")
                tmp.replace(OUT)


def prepare(archive):
    OUT.parent.mkdir(exist_ok=True)
    if archive:
        extract(archive)
    elif OUT.is_file() and OUT.stat().st_size == SIZE:
        with OUT.open("rb") as src:
            if digest(src) != SHA256:
                raise ValueError("Cache checksum mismatch. Run make data ARCHIVE=path/to/release.zip")
    else:
        print(f"Downloading {URL}", flush=True)
        with tempfile.TemporaryFile(dir=OUT.parent) as temp:
            with urllib.request.urlopen(URL, timeout=90, context=download_context()) as response:
                while block := response.read(CHUNK):
                    if temp.tell() + len(block) > 160 * CHUNK:
                        raise ValueError("Unexpected release size")
                    temp.write(block)
            temp.seek(0)
            extract(temp)
    print(f"Verified build/assets.bin  {SHA256}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", help="Use a local Brick ZIP without downloading")
    try:
        prepare(parser.parse_args().archive)
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as exc:
        parser.exit(1, f"Could not prepare game data. {exc}\n")
