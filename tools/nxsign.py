#!/usr/bin/env python3
"""Signs the Switch port's NuWorld.nro for the in-game updater, and checks such signatures.

The updater (src/platform/switch/update_nx.c) refuses a download unless it carries a valid Ed25519 signature made
with the key whose public half is in src/platform/switch/update_key.h. The signature covers a small text, not the
file itself: this port's name, the release tag, the file's size and its SHA-512. So a signature cannot be reused for
another file, nor for another release (an old, vulnerable build passed off as the newest).

  nxsign.py keygen                  prints a new key pair; the private half goes into the GitHub secret
                                    NW_UPDATE_SIGNING_KEY and nowhere else, the public half into update_key.h
  nxsign.py sign TAG FILE           prints the signature (128 hex digits); the key comes from the environment
                                    variable NW_UPDATE_SIGNING_KEY (the release workflow does this)
  nxsign.py verify TAG FILE SIG PUB checks a signature (SIG: a file or the hex text; PUB: 64 hex digits)
  nxsign.py check HEADER            checks that the private key in NW_UPDATE_SIGNING_KEY belongs to one of the
                                    public keys in HEADER (update_key.h), so the builds will accept what it signs

Needs the "cryptography" package (pip install cryptography).
"""
import argparse
import base64
import hashlib
import os
import re
import sys

from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey, Ed25519PublicKey

KEY_VARIABLE = "NW_UPDATE_SIGNING_KEY"


def message(tag: str, path: str) -> bytes:
    """The bytes that are signed. src/updater/verify.c builds the same text; keep them in step."""
    digest = hashlib.sha512()
    size = 0
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 16), b""):
            digest.update(chunk)
            size += len(chunk)
    return f"NuWorld NX update 1\n{tag}\n{size}\n{digest.hexdigest()}\n".encode("ascii")


def private_from_environment() -> Ed25519PrivateKey:
    text = os.environ.get(KEY_VARIABLE, "").strip()
    if not text:
        sys.exit(f"nxsign: {KEY_VARIABLE} is not set. Add the private key as a repository secret with that name "
                 "(Settings > Secrets and variables > Actions); `nxsign.py keygen` makes one.")
    try:
        seed = base64.b64decode(text, validate=True)
        return Ed25519PrivateKey.from_private_bytes(seed)
    except Exception:
        sys.exit(f"nxsign: {KEY_VARIABLE} is not a base64 private key as `nxsign.py keygen` prints it")


def public_raw(key: Ed25519PrivateKey) -> bytes:
    return key.public_key().public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)


def c_array(raw: bytes) -> str:
    rows = []
    for i in range(0, len(raw), 16):
        rows.append("    " + ", ".join(f"0x{b:02x}" for b in raw[i:i + 16]) + ",")
    return "\n".join(rows)


def keygen(_args) -> None:
    key = Ed25519PrivateKey.generate()
    seed = key.private_bytes(serialization.Encoding.Raw, serialization.PrivateFormat.Raw,
                             serialization.NoEncryption())
    pub = public_raw(key)
    print("PRIVATE KEY (secret " + KEY_VARIABLE + "; never commit it, never paste it in a chat or an issue):")
    print(base64.b64encode(seed).decode("ascii"))
    print()
    print("PUBLIC KEY, hex (for `verify`):")
    print(pub.hex())
    print()
    print("PUBLIC KEY, C (replaces the first row of nw_nxup_keys in src/platform/switch/update_key.h):")
    print("    {")
    print(c_array(pub))
    print("    },")


def sign(args) -> None:
    key = private_from_environment()
    print(key.sign(message(args.tag, args.file)).hex())


def verify(args) -> None:
    sig_text = args.sig
    if os.path.isfile(sig_text):
        with open(sig_text, "r", encoding="ascii") as f:
            sig_text = f.read()
    try:
        signature = bytes.fromhex(sig_text.strip())
        public = Ed25519PublicKey.from_public_bytes(bytes.fromhex(args.pub.strip()))
        public.verify(signature, message(args.tag, args.file))
    except (ValueError, InvalidSignature):
        sys.exit("nxsign: the signature does not match")
    print("nxsign: the signature is good")


def check(args) -> None:
    with open(args.header, "r", encoding="utf-8") as f:
        text = f.read()
    table = text[text.index("nw_nxup_keys"):]
    table = table[table.index("{") + 1:table.index("};")]
    rows = [bytes(int(b, 16) for b in re.findall(r"0x([0-9a-fA-F]{2})", row)) for row in re.findall(r"\{([^}]*)\}", table)]
    ours = public_raw(private_from_environment())
    for slot, row in enumerate(rows):
        if row == ours:
            print(f"nxsign: the signing key matches slot {slot} of {args.header} ({ours.hex()[:8]}...)")
            return
    sys.exit(f"nxsign: {KEY_VARIABLE} does not belong to any public key in {args.header}: the builds would refuse "
             "what it signs. Put its public half there (`nxsign.py keygen` prints both halves).")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("keygen").set_defaults(run=keygen)
    p = sub.add_parser("sign")
    p.add_argument("tag")
    p.add_argument("file")
    p.set_defaults(run=sign)
    p = sub.add_parser("verify")
    p.add_argument("tag")
    p.add_argument("file")
    p.add_argument("sig")
    p.add_argument("pub")
    p.set_defaults(run=verify)
    p = sub.add_parser("check")
    p.add_argument("header")
    p.set_defaults(run=check)
    args = parser.parse_args()
    args.run(args)


if __name__ == "__main__":
    main()
