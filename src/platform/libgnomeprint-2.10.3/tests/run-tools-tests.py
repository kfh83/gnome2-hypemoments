#!/usr/bin/env python3
"""Run libgnomeprint's command-line tool tests in a clean temporary directory."""
import os
import pathlib
import subprocess
import sys
import tempfile


def run(cmd, cwd, expect_ok=True, valid_rcs=(0,)):
	res = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
	if expect_ok and res.returncode not in valid_rcs:
		sys.stderr.write(f"FAILED ({res.returncode}): {' '.join(cmd)}\n{res.stdout}\n")
		sys.exit(1)
	if not expect_ok and res.returncode == 0:
		sys.stderr.write(f"UNEXPECTED PASS: {' '.join(cmd)}\n{res.stdout}\n")
		sys.exit(1)
	return res


def main():
	if len(sys.argv) != 7:
		sys.stderr.write("usage: run-tools-tests.py generate pdfcheck fonts pango gpa-test files_dir\n")
		sys.exit(2)

	generate, pdfcheck, fonts, pango, gpa_test, files_dir = sys.argv[1:7]
	files_dir = pathlib.Path(files_dir)

	with tempfile.TemporaryDirectory(prefix="lgp-tests-") as tmp:
		tmp = pathlib.Path(tmp)

		# 1. pdfcheck catches broken xref in shipped bad PDF fixture
		run([pdfcheck, str(files_dir / "pdf_bad.pdf")], tmp, expect_ok=False)

		# 2. generate -> PostScript
		ps_out = tmp / "seq1.ps"
		run([generate, "--backend=ps", "--sequence=1", str(ps_out)], tmp)
		assert ps_out.read_bytes().startswith(b"%!PS-Adobe"), "Invalid PS header"

		# 3. generate -> PDF + pdfcheck
		pdf_out = tmp / "seq1.pdf"
		run([generate, "--backend=pdf", "--sequence=1", str(pdf_out)], tmp)
		assert pdf_out.read_bytes().startswith(b"%PDF-1.4"), "Invalid PDF header"
		run([pdfcheck, str(pdf_out)], tmp)

		# 4. generate -> metafile -> replay to PDF + pdfcheck
		meta_out = tmp / "seq1.meta"
		replay_pdf = tmp / "replay.pdf"
		run([generate, "--backend=meta", "--sequence=1", str(meta_out)], tmp)
		run([generate, "--backend=pdf", f"--replay={meta_out}", str(replay_pdf)], tmp)
		run([pdfcheck, str(replay_pdf)], tmp)

		# 5. fonts discovery
		res = run([fonts, "--dump"], tmp)
		assert "Sans Regular" in res.stdout, "Sans Regular missing from font dump"

		# 6. pango -> PS and PDF (UTF-8 + markup)
		pango_ps = tmp / "pango.ps"
		pango_pdf = tmp / "pango.pdf"
		run([pango, "-o", str(pango_ps), str(files_dir / "test.utf8")], tmp)
		assert pango_ps.read_bytes().startswith(b"%!PS-Adobe"), "Invalid Pango PS"
		markup_in = tmp / "markup.txt"
		markup_in.write_text("<b>Bold</b> <u>Underlined</u> <span underline=\"double\">Double</span>\n", encoding="utf-8")
		run([pango, "--markup", "--pdf", "-o", str(pango_pdf), str(markup_in)], tmp)
		run([pdfcheck, str(pango_pdf)], tmp)

		# 7. gpa-test cases 1..7 (7 returns 99 = TEST_GPA_SUCCESS_LAST)
		for num in range(1, 8):
			run([gpa_test, f"--num={num}"], tmp, valid_rcs=(0, 99))

	return 0


if __name__ == "__main__":
	sys.exit(main())
