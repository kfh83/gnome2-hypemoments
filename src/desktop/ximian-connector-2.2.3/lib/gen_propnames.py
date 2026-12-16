#!/usr/bin/env python3
import pathlib, sys

mode, tmpl_path, props_path, out_path = sys.argv[1:5]
tmpl = pathlib.Path(tmpl_path).read_text().splitlines()
props = pathlib.Path(props_path).read_text().splitlines()

out = []
for line in tmpl:
    if line.startswith("@AUTOGENERATE@"):
        for p in props:
            if p.startswith("x"):
                parts = p.split()
                if len(parts) >= 2:
                    tag, name = parts[0], parts[1]
                    if mode == "h":
                        out.append(f'#define {name:<39} E2K_NS_MAPI_PROPTAG "{tag}"')
                    elif mode == "c":
                        out.append(f'\t{{ "{tag}", "{name}" }},')
                    elif mode == "tags":
                        out.append(f'#define E2K_PROPTAG_{name:<39} 0{tag}')
    else:
        out.append(line)

pathlib.Path(out_path).write_text("\n".join(out) + "\n")
