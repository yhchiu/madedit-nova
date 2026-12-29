"""Measure the three highlighting settings without touching milestone snapshots."""

import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tests"))
import syntax_performance as bench
import syntax_stress


def cases():
    common = bench.fixtures()
    stress = syntax_stress.fixtures(25)
    name, data, mode = common["nested"]
    yield "nested", common["nested"]
    for scale in (1, 4):
        row = data.splitlines(keepends=True)[0]
        yield f"nested_{scale}m", (name, row * (scale * 1048576 // len(row) + 1), mode)
    for key in ("deep_tsx", "vue_sections", "one_block", "raw_rust", "open_csv"):
        yield key, stress[key]
    for key in ("cpp", "large"):
        yield key, common[key]


def measure(package, key, case, level):
    name, data, mode = case
    with TemporaryDirectory(prefix="md-level-") as tmp:
        root = Path(tmp)
        bench.install(package, root)
        (root / name).write_bytes(data)
        (root / "cases").write_text(f"{key} {name} {mode}\n")
        env = bench.environment(tmp, "syntax")
        config = Path(env["XDG_CONFIG_HOME"]) / "madedit-nova/madedit-nova.cfg"
        config.parent.mkdir(parents=True)
        config.write_text(f"[MadEdit]\nSyntaxHighlighting={level}\n")
        result = bench.launch(root, env)
        if f"SyntaxHighlighting={level}" not in config.read_text().splitlines():
            raise ValueError("setting did not persist")
        if mode not in bench.NO_REPLAY:
            expected = sum(map(len, data.decode("utf-8").splitlines()[:16]))
            if any(result[f"{key}.parse.chars.{s}"] != expected for s in bench.SUMMARY):
                raise ValueError("unexpected scan length")
        return {k[len(key)+1:]: v for k, v in result.items() if k.startswith(key + ".")}


def main(package, output):
    report = {"identity": bench.identity(package), "cases": {}}
    levels = [("Full", 1), ("Basic", 0), ("Off", 2)]
    with output.open("x") as out:
        for key, case in cases():
            samples = report["cases"][key] = {"bytes": len(case[1])}
            for label, level in levels:
                samples[label] = measure(package, key, case, level)
                print(key, label, samples[label].get("input.middle.ms.p95"), flush=True)
            if len({samples[label]["syntax"] for label, _ in levels}) != 1:
                raise ValueError("syntax mismatch")
            levels.append(levels.pop(0))
        json.dump(report, out, indent=2)


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
