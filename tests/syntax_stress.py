"""Supplementary scenarios, measured separately from the four common snapshots."""

import argparse
import json
from pathlib import Path

import syntax_performance as bench


def fixtures(stage):
    # The first snapshot predates these stress cases. Never merge them
    # into the shared series or imply a measurement on the initial build.
    workloads = {
        'pipeline': ('pipe.ps1', '$item' + ' | Get-Item | Write-Output' * 40, 'type'),
        'type_chain': ('types.ts', 'type Values<T> = ' + ' | '.join('T[' + str(n) + ']' for n in range(128)), 'type'),
        'build_script': ('many.cmake', 'set(OUT "sample") # build folder', 'type'),
        'recipes': ('many.mk', 'all: app\n\techo $(OUTPUT)', 'type'),
        'settings': ('settings.json', '{"items":[1,2,3],"active":true}', 'type'),
        'comments': ('settings.jsonc', '{"items":[1,2,3]} // comment', 'type'),
        'source': ('many.cpp', 'constexpr int value = 42;', 'comment'),
        'script': ('many.py', 'async def fun():\n    await task()', 'paste'),
        'php_script': ('many.php', '<?php namespace App; ?>', 'type'),
        'toml_config': ('many.toml', 'key = "sample" # comment', 'type'),
        'ini_config': ('many.ini', '[section]\nname = "sample"', 'type'),
        'kotlin_script': ('many.kt', 'data class X(val value: Int)', 'type'),
    }
    if stage >= 19:
        workloads.update({
            'swift_types': ('view.swift', 'let a: Int? = nil', 'type'),
            'dart_async': ('main.dart', 'void f() async { await g(); }', 'type'),
            'r_vector': ('vector.R', 'v <- c(' + '1,2,' * 256 + '3)', 'type'),
            'zig_expr': ('value.zig', 'const x = @as(u32, 1);', 'type'),
            'styles': ('style.scss', '.item' * 100 + ' { ' * 12 + 'color: #bbb;' + ' }' * 12, 'type'),
            'queries': ('query.gql', 'query App { item { id name } }', 'type'),
            'hcl_config': ('plan.tf', 'variable "n" { type = number }', 'type'),
            'schema': ('data.proto', 'message Id { uint64 id = 1; }', 'type'),
            'hardware': ('chip.sv', 'always_ff @(posedge clk) q <= d;', 'type'),
            'tabular': ('report.tsv', 'a\t\t"entry"\t42', 'disk'),
        })
    cases = {}
    for key, (filename, line, action) in workloads.items():
        row = (line + '\n').encode()
        cases[key] = filename, row * (1048576 // len(row) + 1), action
    if stage >= 19:
        cases['open_csv'] = 'open.csv', b'"field' + (b',,' * 128 + b'line\n') * 4096, 'type'
    return cases


def observe(package):
    version = bench.identity(package)
    cases = fixtures(int(package.name))
    data, languages = {}, {}
    for key, case in cases.items():
        print(key, flush=True)
        sample = bench.sample(package, (key, case))
        sample.pop('startup_ms')
        if sample.pop('definitions') != version['definitions']:
            raise ValueError('inconsistent definitions')
        languages[key] = sample.pop(key + '.syntax')
        data.update(sample)
    if (not all(languages.values()) or version != bench.identity(package) or
            data.keys() != bench.expected_metrics(cases) - bench.expected_metrics({})):
        raise ValueError('incomplete stress run')
    return dict(kind='stress', version=version, corpus=bench.corpus_digest(cases),
                measurements=data, languages=languages)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    parser.add_argument('report', type=Path)
    args = parser.parse_args()
    with args.report.open('x') as output:
        json.dump(observe(args.package), output, sort_keys=True, allow_nan=False)
