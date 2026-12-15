#!/usr/bin/env python3
"""Smoke test launching the built yelp executable in an isolated display, Bonobo, and GConf environment."""
import os
import pathlib
import signal
import subprocess
import sys
import tempfile
import time


def main() -> int:
	if len(sys.argv) != 2:
		print("usage: test-app.py <yelp-binary>", file=sys.stderr)
		return 2

	yelp_bin = sys.argv[1]
	gconftool = os.environ["TEST_GCONFTOOL"]
	schemas = os.environ["TEST_SCHEMAS"]

	subprocess.run(
		[gconftool, f"--install-schema-file={schemas}"],
		check=True,
		stdout=subprocess.DEVNULL,
	)

	with tempfile.TemporaryDirectory(prefix="yelp-app-") as tmp:
		html = pathlib.Path(tmp, "hello.html")
		html.write_text(
			"<html><head><title>Yelp Smoke Test</title></head>"
			"<body><h1>Hello Yelp</h1></body></html>\n"
		)

		env = dict(os.environ, MANPATH="")
		proc = subprocess.Popen(
			[yelp_bin, f"file://{html}"],
			env=env,
			stdout=subprocess.PIPE,
			stderr=subprocess.PIPE,
			text=True,
		)

		# Give yelp time to initialize Bonobo, GConf, GtkHtml2, and open the window.
		time.sleep(2.0)

		if proc.poll() is not None:
			out, err = proc.communicate(timeout=5)
			print(f"yelp exited prematurely with {proc.returncode}", file=sys.stderr)
			print(out, file=sys.stderr)
			print(err, file=sys.stderr)
			return 1

		proc.send_signal(signal.SIGTERM)
		try:
			out, err = proc.communicate(timeout=10)
		except subprocess.TimeoutExpired:
			proc.kill()
			out, err = proc.communicate()
			print("yelp did not exit after SIGTERM", file=sys.stderr)
			print(err, file=sys.stderr)
			return 1

		if "AddressSanitizer" in err or "runtime error:" in err:
			print("sanitizer error in yelp stderr:", file=sys.stderr)
			print(err, file=sys.stderr)
			return 1

		return 0


if __name__ == "__main__":
	sys.exit(main())
