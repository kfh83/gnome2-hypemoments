#!/usr/bin/env python3
"""Assemble a build-tree YELP_DATA_DIR for running Yelp tests without installing."""
import argparse
import os
import pathlib
import shutil


def link_or_copy(src: pathlib.Path, dst: pathlib.Path) -> None:
	dst.parent.mkdir(parents=True, exist_ok=True)
	if dst.exists() or dst.is_symlink():
		if dst.is_dir() and not dst.is_symlink():
			shutil.rmtree(dst)
		else:
			dst.unlink()
	os.symlink(src.resolve(), dst)


def main() -> None:
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("--src-root", required=True, type=pathlib.Path)
	parser.add_argument("--toc-xml", required=True, type=pathlib.Path)
	parser.add_argument("--man-xml", required=True, type=pathlib.Path)
	parser.add_argument("--db2html-xsl", required=True, type=pathlib.Path)
	parser.add_argument("--db-title-xsl", required=True, type=pathlib.Path)
	parser.add_argument("--out-dir", required=True, type=pathlib.Path)
	parser.add_argument("--stamp", required=True, type=pathlib.Path)
	args = parser.parse_args()

	out = args.out_dir
	out.mkdir(parents=True, exist_ok=True)

	link_or_copy(args.toc_xml, out / "toc.xml")
	link_or_copy(args.man_xml, out / "man.xml")
	link_or_copy(args.src_root / "data" / "scrollkeeper.xml", out / "scrollkeeper.xml")
	link_or_copy(args.src_root / "data" / "default.css", out / "default.css")
	link_or_copy(args.src_root / "data" / "ui", out / "ui")
	link_or_copy(args.src_root / "data" / "icons", out / "icons")

	xslt_dir = out / "xslt"
	xslt_dir.mkdir(parents=True, exist_ok=True)
	link_or_copy(args.db2html_xsl, xslt_dir / "db2html.xsl")
	link_or_copy(args.db_title_xsl, xslt_dir / "db-title.xsl")
	for name in ("toc2html.xsl", "man2html.xsl", "info2html.xsl"):
		link_or_copy(args.src_root / "stylesheets" / name, xslt_dir / name)

	args.stamp.write_text("ok\n")


if __name__ == "__main__":
	main()
