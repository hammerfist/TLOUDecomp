"""Run the complete audit on a fixed, local snapshot. All checks use the same bytes."""
import argparse
import hashlib
import json
from pathlib import Path
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

import archive_check
import evidence
import matrix_check
import summary_check

BASE = Path(__file__).resolve().parent
SURVEY = BASE.parent / 'results.zip'
DIGEST = 'b596ccf9620a763e72fe1bb90b618272746d464d30c3cfb432ef5b307343b866'
TABLES = ('bool-baseline.csv', 'bool-current.csv')


def merge(source, tables, dest):
    """Add the two supplementary measurement tables without changing any historic payload."""
    with ZipFile(source) as src, ZipFile(dest, 'x', compression=ZIP_DEFLATED) as out:
        lines = []
        for name in sorted(set(src.namelist()).union(TABLES) - {'SHA256SUMS.txt'}):
            if name in TABLES:
                if name in src.namelist():
                    raise ValueError(f'Table already present {name}')
                data = (tables / name).read_bytes()
            else:
                data = src.read(name)
            lines.append(hashlib.sha256(data).hexdigest() + '  ' + name + '\n')
            out.writestr((ZipInfo(name, (2026,12,16,0,0,0))), data, compress_type=ZIP_DEFLATED)
        out.writestr(ZipInfo('SHA256SUMS.txt', (2026,12,16,0,0,0)),
                     ''.join(lines), compress_type=ZIP_DEFLATED)


def run(source, expected, tables=None, save=None):
    if save and not tables:
        raise ValueError('Saving a supplemented archive requires --tables')
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / 'snapshot.zip'
        with source.open('rb') as f:
            limit = 64 * 1024 * 1024
            data = f.read(limit + 1)
            if len(data) > limit:
                raise ValueError('Input too large')
            path.write_bytes(data)
        del data
        original = archive_check.validate_archive(path, expected_sha256=expected)
        matrix = matrix_check.check_matrix(path)
        summary = summary_check.check(path)
        details = evidence.check(path)
        report = dict(archive=original, matrix=matrix, summary_groups=len(summary['counts']),
                      strongest=summary['counts']['strongest'], details=details)
        if tables:
            new = Path(temp) / 'combined.zip'
            merge(path, tables, new)
            report['combined'] = archive_check.validate_archive(new)
            revised = evidence.check(new)
            if revised['unsupported_flags'] or not revised['supplemental']:
                raise ValueError('Supplemental evidence incomplete')
            report['supplemental_rows'] = revised['supplemental']
            if save:
                with save.open('xb') as f:
                    f.write(new.read_bytes())
        report['status'] = 'incomplete' if details['unsupported_flags'] and not tables else 'consistent'
        return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, default=SURVEY, nargs='?')
    parser.add_argument('--sha256', default=DIGEST, help='Trusted digest, defaults to PR 15')
    parser.add_argument('--tables', type=Path, help='Directory holding the two extra Boolean CSVs')
    parser.add_argument('--save', type=Path, help='Create new ZIP only after validation')
    opts = parser.parse_args()
    try:
        result = run(opts.source, opts.sha256, opts.tables, opts.save)
    except (ValueError, KeyError, OSError) as exc:
        parser.exit(1, f'Audit failed: {exc}\n')
    print(json.dumps(result, indent=2, sort_keys=True))
    return 2 if result['status'] == 'incomplete' else 0


if __name__ == '__main__':
    raise SystemExit(main())
