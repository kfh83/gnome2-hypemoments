"""Validate the three GNOME 2.10 user documentation guides and their preinstalled OMF files."""

import argparse
import pathlib
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ElementTree

GUIDES = (
    ("gnome2-user-guide", "user-guide", "user-guide.xml", "user-guide-C.omf"),
    ("gnome2-accessibility-guide", "gnome-access-guide", "gnome-access-guide.xml", "gnome-access-guide-C.omf"),
    ("gnome2-system-admin-guide", "system-admin-guide", "system-admin-guide.xml", "system-admin-guide-C.omf"),
)

# Anchor IDs linked by Control Center capplets and gnome-applets help buttons.
EXPECTED_USER_GUIDE_IDS = (
    "goscustdesk-7",
    "goscustdesk-12",
    "goscustdesk-70",
    "goscustdoc-2",
    "goscustperiph-2",
)


def check_figures(manual_dir):
    missing = []
    for xml_path in sorted(manual_dir.glob("*.xml")):
        text = xml_path.read_text(encoding="utf-8", errors="replace")
        for match in re.finditer(r'fileref\s*=\s*"([^"]+)"', text):
            target = manual_dir / match.group(1)
            if not target.is_file():
                missing.append(f"{xml_path.name}: {match.group(1)}")
    assert not missing, f"missing figure references in {manual_dir}: {missing}"


def check_omf(omf_path, expected_url):
    root = ElementTree.parse(omf_path).getroot()
    assert root.tag == "omf", f"unexpected root {root.tag} in {omf_path}"
    resource = root.find("resource")
    assert resource is not None, f"missing <resource> in {omf_path}"
    title = (resource.findtext("title") or "").strip()
    assert title, f"empty <title> in {omf_path}"
    identifier = resource.find("identifier")
    assert identifier is not None, f"missing <identifier> in {omf_path}"
    url = identifier.get("url")
    assert url == expected_url, f"{omf_path.name}: expected url {expected_url!r}, got {url!r}"
    relation = resource.find("relation")
    assert relation is not None and relation.get("seriesid"), f"missing seriesid in {omf_path}"
    subject = resource.find("subject")
    assert subject is not None and subject.get("category") == "GNOME|Desktop", f"bad subject in {omf_path}"


def check_user_guide_ids(xmllint, doc_path):
    out = subprocess.check_output(
        [xmllint, "--nonet", "--noent", str(doc_path)],
        stderr=subprocess.DEVNULL,
        text=True,
    )
    for anchor in EXPECTED_USER_GUIDE_IDS:
        assert f'id="{anchor}"' in out, f"missing anchor id {anchor!r} in {doc_path.name}"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source_root", type=pathlib.Path)
    parser.add_argument("help_dir", type=pathlib.Path)
    parser.add_argument("xmllint")
    parser.add_argument("--xsltproc", default=None)
    parser.add_argument("--db2html", default=None)
    parser.add_argument("--omf", nargs="+", type=pathlib.Path, required=True)
    args = parser.parse_args()

    omf_by_name = {p.name: p for p in args.omf}

    for folder, docname, xml_name, omf_name in GUIDES:
        manual_dir = args.source_root / folder / "C"
        doc_path = manual_dir / xml_name
        assert doc_path.is_file(), f"missing {doc_path}"

        res = subprocess.run(
            [args.xmllint, "--noout", "--nonet", "--valid", str(doc_path)],
            capture_output=True,
            text=True,
        )
        assert res.returncode == 0, f"xmllint --valid failed on {doc_path}: {res.stderr}"

        check_figures(manual_dir)

        assert omf_name in omf_by_name, f"missing generated OMF {omf_name}"
        expected_url = f"file:{args.help_dir / docname / 'C' / xml_name}"
        check_omf(omf_by_name[omf_name], expected_url)

        if args.xsltproc and args.db2html:
            with tempfile.TemporaryDirectory() as tmpdir:
                xres = subprocess.run(
                    [args.xsltproc, "--nonet", "--noout", args.db2html, str(doc_path)],
                    cwd=tmpdir,
                    capture_output=True,
                    text=True,
                )
                assert xres.returncode == 0, f"xsltproc failed on {doc_path}: {xres.stderr}"
                chunks = list(pathlib.Path(tmpdir).glob("*.xhtml"))
                assert chunks, f"xsltproc produced no .xhtml output for {doc_path}"

    check_user_guide_ids(args.xmllint, args.source_root / "gnome2-user-guide/C/user-guide.xml")


if __name__ == "__main__":
    main()
