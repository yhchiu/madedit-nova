"""One local observation per build. These reports cannot serve as calibrations."""
import argparse
import csv
import json
import math
from pathlib import Path
import sys

import syntax_performance as bench


def cases():
    samples = bench.fixtures()
    # Use identical input even on builds where the detector selects plain text.
    extra = {
        'shell': ('run.bash', 'if true; then echo ok; fi'),
        'stub': ('api.pyi', 'def f(x: int) -> int: ...'),
        'ruby': ('Gemfile', 'gem "sample"'),
        'inline': ('api.ipp', 'inline int f() { return 0; }'),
        'csx': ('sample.csx', 'var s = nameof(x);'),
        'sql': ('schema.ddl', 'CREATE TABLE t (id INT);'),
        'mdown': ('post.mdown', '# Heading'),
        'svg': ('icon.svg', '<svg><path/></svg>'),
        'jsonl': ('rows.jsonl', '{"id":1}'),
        'html': ('page.html', '<main><script>let a = 1;</script></main>'),
        'css': ('layout.css', '.grid { display: grid; gap: 1em; }'),
        'php': ('page.php', '<?php namespace App; ?>'),
        'java': ('Sample.java', 'record A(int i) {}'),
        'csharp': ('test.cs', 'async Task F() { await Run(); }'),
        'powershell': ('pipe.ps1', '$x | Get-Item | Write-Output'),
        'rust': ('main.rs', 'let s = r##"a"#b"##;'),
        'go': ('main.go', 'go f(\x60a\nb\x60)'),
        'kotlin': ('build.gradle.kts', 'data class A(val id: Int)'),
        'toml': ('Cargo.toml', '[a]\nflag = true'),
        'ini': ('user.ini', '[section]\nkey=value'),
        'jsonc': ('data.jsonc', '{"a": 1} // note'),
        'docker': ('Dockerfile', 'FROM scratch'),
        'dotenv': ('.env', 'COLOR="blue"'),
        'ignore': ('.gitignore', '!src/*.cpp'),
        'cmake': ('build.cmake', 'set(OUT "${DIR}")'),
        'make': ('rules.mk', 'all: main\n\techo $(OUT)'),
        'swift': ('view.swift', 'let name: String? = nil'),
        'dart': ('main.dart', 'void f() async { await g(); }'),
        'r': ('plot.R', 'x <- c(1, 2) |> sum()'),
        'zig': ('main.zig', 'const size = @sizeOf(u32);'),
        'scss': ('style.scss', '$gap: 1px; .row { gap: $gap; }'),
        'sass': ('style.sass', '.row\n  gap: $gap'),
        'less': ('style.less', '.row { gap: @gap; }'),
        'graphql': ('query.gql', 'query Q { user { id } }'),
        'terraform': ('main.tf', 'variable "name" { type = string }'),
        'proto': ('data.proto', 'message A { int32 id = 1; }'),
        'sv': ('top.sv', 'always_ff @(posedge clk) q <= d;'),
        'tsv': ('rows.tsv', 'a\t\t"中"\tc'),
        'csv_open': ('quote.csv', '"one,two'),
        'jsx': ('page.jsx', 'const el = <A x={a}/>;'),
        'svelte': ('view.svelte', '<script>let a = 1;</script>\n<p>{a}</p>'),
        'article': ('article.md', '**Bold** and [ref](doc)'),
    }
    for key, (filename, text) in extra.items():
        samples[key] = filename, (text + '\n').encode() * 160, 'type'
    samples['large_log'] = 'events.log', b'INFO event\n' * 100000, 'disk'
    samples['long_csv'] = 'wide.csv', b'a,' * 8192 + b'"a,b"\n' + b'a,b\n' * 160, 'wrap'
    samples['long_fence'] = 'sample.md', b'~~~js\n' + b'let a = 1;\n' * 4096 + b'~~~\n', 'fence'
    return samples


def validate(report, samples):
    if (report['kind'] != 'observation' or report['corpus'] != bench.corpus_digest(samples)
            or report['languages'].keys() != samples.keys() or not all(report['languages'].values())):
        raise ValueError('incompatible observations')
    data = report['measurements']
    if data.keys() != bench.expected_metrics(samples) or not all(
            type(x) in (float, int) and math.isfinite(x) and x >= 0 for x in data.values()):
        raise ValueError('invalid or missing measurement')
    for name in ('text', 'cpp', 'disk'):
        if data[name + '.input.start.lines.max'] >= samples[name][1].count(b'\n'):
            raise ValueError('full rescan in ' + name)


def observe(package):
    samples = cases()
    version = bench.identity(package)
    count = version['definitions']
    data, = bench.startup_pair([package], (0,), [count])
    report = dict(kind='observation', version=version, corpus=bench.corpus_digest(samples),
                  languages={}, measurements=data)
    for key in [None, *samples]:
        print(key or 'idle', file=sys.stderr, flush=True)
        values = bench.sample(package, (key, samples[key]) if key else None)
        values.pop('startup_ms')
        if key:
            report['languages'][key] = values.pop(key + '.syntax')
        if values.pop('definitions') != count or values.keys() & data.keys():
            raise ValueError('inconsistent snapshot or duplicate key')
        data.update(values)
    if version != bench.identity(package):
        raise ValueError('snapshot changed')
    validate(report, samples)
    return report


def load_reports(paths):
    reports = []
    for stage, path in zip(('01', '14', '19', '25'), paths):
        report = json.loads(path.read_text())
        if path.stem != stage or report.get('version') != bench.identity(path.parent / stage):
            raise ValueError('expected matching report and snapshot for ' + stage)
        if any(r['version'] == report['version'] for r in reports):
            raise ValueError('duplicate milestone snapshot')
        reports.append(report)
    return reports


def compare(reports, stream):
    samples = cases()
    for report in reports:
        validate(report, samples)
    writer = csv.writer(stream)
    writer.writerow(['metric', 'primary', '01', '14', '19', '25',
                     '14-01', '19-14', '25-19', '19-01', '25-01'])
    limits = bench.margins(samples)
    for key in sorted(bench.expected_metrics(samples)):
        a, b, c, d = (report['measurements'][key] for report in reports)
        writer.writerow([key, int(key in limits), a, b, c, d] +
                        [round(delta, 6) for delta in (b-a, c-b, d-c, c-a, d-a)])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    run = commands.add_parser('observe')
    run.add_argument('package', type=Path)
    run.add_argument('output', type=Path)
    diff = commands.add_parser('compare')
    diff.add_argument('reports', type=Path, nargs=4)
    args = parser.parse_args()
    if args.command == 'observe':
        with args.output.open('x') as out:
            json.dump(observe(args.package), out, sort_keys=True, allow_nan=False)
    else:
        compare(load_reports(args.reports), sys.stdout)
