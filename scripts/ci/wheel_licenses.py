#!/usr/bin/env python3
"""Add approved public release notices to a bin-to-wheel artifact in place.

Usage: wheel_licenses.py WHEEL NOTICE_DIRECTORY
The directory must contain LICENSE, ERPL-PROTO-LICENSE and ERPL-PROTO-NOTICE.
No dependency source or other files from that directory are included.
"""

import argparse
import base64
import csv
from email import policy
from email.parser import BytesParser
import hashlib
import io
import os
from pathlib import Path, PurePosixPath
import tempfile
import zipfile


NOTICES = ("LICENSE", "ERPL-PROTO-LICENSE", "ERPL-PROTO-NOTICE", "REPROC-LICENSE")
EXPRESSION = "Apache-2.0 AND BUSL-1.1"


def inject_licenses(wheel: Path, notices: Path) -> None:
    approved = {name: (notices / name).read_bytes() for name in NOTICES}
    if any(not content.strip() for content in approved.values()):
        raise ValueError("approved license and notice files must not be empty")
    with zipfile.ZipFile(wheel) as source:
        infos = source.infolist()
        names = [info.filename for info in infos]
        if len(names) != len(set(names)):
            raise ValueError("wheel contains duplicate archive entries")
        for name in names:
            path = PurePosixPath(name)
            if path.is_absolute() or ".." in path.parts or "\\" in name:
                raise ValueError("wheel contains an unsafe archive path")
        roots = {name.split("/", 1)[0] for name in names
                 if name.split("/", 1)[0].endswith(".dist-info")}
        if len(roots) != 1:
            raise ValueError("wheel must contain exactly one top-level .dist-info directory")
        root = roots.pop()
        for required in ("METADATA", "WHEEL", "RECORD"):
            if f"{root}/{required}" not in names:
                raise ValueError(f"wheel is missing {required}")
        if any(f"{root}/RECORD{suffix}" in names for suffix in (".jws", ".p7s")):
            raise ValueError("cannot rewrite a signed wheel")
        contents = {info.filename: source.read(info) for info in infos}
        comment = source.comment

    wheel_metadata = BytesParser(policy=policy.default).parsebytes(contents[f"{root}/WHEEL"])
    platform_tags = [platform for tag in wheel_metadata.get_all("Tag", [])
                     for platform in tag.rsplit("-", 1)[-1].split(".")]
    if any(tag.startswith("macosx_") for tag in platform_tags):
        notice = (notices / "MIT-KRB5-NOTICE").read_bytes()
        if not notice.strip():
            raise ValueError("macOS MIT Kerberos notice must not be empty")
        approved["MIT-KRB5-NOTICE"] = notice

    metadata_path = f"{root}/METADATA"
    metadata = BytesParser(policy=policy.default).parsebytes(contents[metadata_path])
    for field in ("Metadata-Version", "Name", "Version"):
        if len(metadata.get_all(field, [])) != 1 or not metadata[field]:
            raise ValueError(f"wheel metadata must contain exactly one {field}")
    if metadata.defects:
        raise ValueError("wheel contains malformed metadata")
    # bin-to-wheel currently emits the CLI's SPDX expression in the legacy field.
    # Only convert the known approved expression; never guess at license prose.
    licenses = metadata.get_all("License-Expression", []) or metadata.get_all("License", [])
    if licenses != [EXPRESSION]:
        raise ValueError(f"release wheel must declare license expression {EXPRESSION}")
    del metadata["License"]
    del metadata["License-Expression"]
    metadata["License-Expression"] = EXPRESSION
    metadata.replace_header("Metadata-Version", "2.4")
    license_files = list(dict.fromkeys(metadata.get_all("License-File", []) + list(approved)))
    del metadata["License-File"]
    for name in license_files:
        metadata["License-File"] = name
    contents[metadata_path] = metadata.as_bytes(
        policy=policy.default.clone(max_line_length=0, utf8=True))
    for name, content in approved.items():
        contents[f"{root}/licenses/{name}"] = content

    record_path = f"{root}/RECORD"
    record = io.StringIO(newline="")
    writer = csv.writer(record, lineterminator="\n")
    for name, content in contents.items():
        if name == record_path:
            continue
        digest = base64.urlsafe_b64encode(hashlib.sha256(content).digest()).rstrip(b"=").decode("ascii")
        writer.writerow((name, "sha256=" + digest, len(content)))
    writer.writerow((record_path, "", ""))
    contents[record_path] = record.getvalue().encode("utf-8")

    # Keep the input intact on errors, including replacement failures on Windows.
    descriptor, temporary = tempfile.mkstemp(prefix=".wheel-licenses-", suffix=".whl", dir=wheel.parent)
    try:
        with os.fdopen(descriptor, "w+b") as output:
            with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED) as target:
                target.comment = comment
                for info in infos:
                    target.writestr(info, contents.pop(info.filename))
                for name, content in contents.items():
                    target.writestr(name, content)
        os.replace(temporary, wheel)
    finally:
        Path(temporary).unlink(missing_ok=True)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wheel", type=Path)
    parser.add_argument("notices", type=Path)
    args = parser.parse_args()
    try:
        inject_licenses(args.wheel, args.notices)
    except (OSError, ValueError, zipfile.BadZipFile, RuntimeError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
