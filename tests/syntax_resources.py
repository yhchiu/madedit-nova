"""Check the shipped syntax registry and both Automake manifests."""
from pathlib import Path
import re
import unittest

SYNTAX = Path(__file__).resolve().parents[1] / 'syntax'


class Registry(unittest.TestCase):
    def test_titles_and_mappings(self):
        titles = set()
        for path in SYNTAX.glob('syntax_*.syn'):
            title, = re.findall(r'^Title=(.+)$', path.read_text(), re.M | re.I)
            self.assertTrue(title.strip())
            self.assertNotIn(title.strip().casefold(), titles, path)
            titles.add(title.strip().casefold())
        for table in SYNTAX.glob('*.list'):
            seen = set()
            for line in table.read_text().splitlines():
                if not line.strip() or line.lstrip().startswith('#'):
                    continue
                key, filename = line.split()
                if table.name != 'firstline.list':
                    key = key.casefold()
                self.assertNotIn(key, seen, table)
                seen.add(key)
                self.assertTrue((SYNTAX / filename).is_file(), line)

    def test_manifests(self):
        definitions = sorted(p.name for p in SYNTAX.glob('syntax_*.syn'))
        for name in ('Makefile.am', 'Makefile.in'):
            self.assertEqual(definitions, sorted(re.findall(
                r'syntax_[\w-]+\.syn', (SYNTAX / name).read_text())), name)
            root = SYNTAX.parent
            files = (root / name).read_text().split()
            for pattern in ('tests/*syntax*', 'src/MadEdit/Mad*.h'):
                for path in root.glob(pattern):
                    if path.is_file():
                        self.assertIn(path.relative_to(root).as_posix(), files, name)


if __name__ == '__main__':
    unittest.main()
