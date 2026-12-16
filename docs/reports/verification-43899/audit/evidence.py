"""Audit the reporting chain without unpacking or executing archive content."""
import csv
import io
import json
from itertools import zip_longest
from zipfile import ZipFile


def require(condition, detail):
    if not condition:
        raise ValueError(detail)


def table(z, name):
    with z.open(name + '.csv') as stream, io.TextIOWrapper(stream, encoding='utf-8-sig', newline='') as text:
        reader = csv.DictReader(text, strict=True)
        fields = reader.fieldnames
        require(fields and len(fields) == len(set(fields)) and all(fields), f'{name}: malformed header')
        for row in reader:
            require(None not in row and None not in row.values(), f'{name}:{reader.line_num}: wrong column count')
            yield row


def viewer(html, rows):
    """Read JSON literals as inert data. No browser or JavaScript runtime needed."""
    start = 'const data='
    require(html.count(start) == 1, 'Expected one embedded data table')
    decoder = json.JSONDecoder()
    data, end = decoder.raw_decode(html, html.index(start) + len(start))
    marker = ',fields='
    require(html.startswith(marker, end), 'Missing field names')
    fields, end = decoder.raw_decode(html, end + len(marker))
    require(isinstance(data, list) and html.startswith(';', end), 'Invalid embedded table')
    require(rows and fields == list(next(iter(rows.values()))), 'Viewer fields differ from CSV')
    for index, (shown, published) in enumerate(zip_longest(data, rows.values()), 1):
        require(isinstance(shown, list) and published is not None, f'Viewer row count differs at {index}')
        expected = [int(value) if name in ('size', 'study') and value else value for name, value in published.items()]
        require(shown == expected and all(type(v) is type(w) for v, w in zip(shown, expected)),
                f'Viewer row {index} differs at {published["address"]}')
    return len(data)


def observation(raw):
    status = raw['verdict']
    if int(raw['budget']):
        status = 'cutoff'
    elif status == 'pass' and raw['returned'] == raw['count'] and float(raw['normal']) == 1:
        status = 'full'
    normal = '' if status in ('unsupported', 'cutoff') else raw['normal']
    return status, raw['returned'], normal, raw['category'], raw['first_diff']


def join_replays(entries, pending):
    reproduced = 0
    changed = set()
    for replay in entries:
        key = replay['survey'], replay['address'], replay['compiler']
        expected = pending.pop(key, None)
        require(expected is not None, f'Unexpected or repeated replay {key}')
        require(expected == (replay['seed'], replay['original_category']), f'Replay provenance mismatch {key}')
        same = replay['replay_verdict'] == 'fail' and replay['replay_category'] == expected[1]
        require(replay['reproduced'] == str(int(same)), f'Incorrect reproduction flag {key}')
        reproduced += same
        if not same:
            changed.add(replay['address'])
    require(not pending, f'Missing {len(pending)} replays')
    return reproduced, sorted(changed)


def primary(z, ledger):
    pending = {}
    seen = set()
    hashes = {}
    for survey in ('strict8', 'supplement8', 'window200', 'remaining64', 'supplement64', 'current8', 'current64'):
        for raw in table(z, 'runs/' + survey):
            address, compiler, count = raw['address'], raw['compiler'], raw['count']
            result = ledger[address]
            if (result['inputs'] == 'updated') != survey.startswith('current'):
                continue
            key = address, compiler, count
            require(key not in seen and result['combined'] != 'synthetic', f'Extra primary row {key}')
            seen.add(key)
            digest = raw['object_sha256']
            require(hashes.setdefault((address, compiler), digest) == digest, f'Input changed between windows {key}')
            projected = tuple(result[f'{f}_{compiler}_{count}'] for f in ('verdict','returned','normal','category','seed'))
            require(observation(raw) == projected, f'Ledger projection mismatch {key}')
            if projected[0] == 'fail':
                pending[survey, address, compiler] = projected[-1], projected[-2]
    require(len(seen) == 4 * sum(x['combined'] != 'synthetic' for x in ledger.values()), 'Primary count mismatch')
    failures = len(pending)
    same, changed = join_replays(table(z, 'replays'), pending)
    return dict(observations=len(seen), replays=failures, reproduced=same, changed_addresses=changed), hashes


def check(path):
    with ZipFile(path) as z:
        ledger = {}
        for row in table(z, 'verification'):
            require(row['address'] not in ledger, 'Duplicate ledger address')
            ledger[row['address']] = row
        count = viewer(z.read('verification.html').decode('utf8'), ledger)
        result, hashes = primary(z, ledger)
        from followups import followups, retries
        return dict(viewer_rows=count, **result, **followups(z, ledger, hashes), **retries(z, ledger, hashes))


if __name__ == '__main__':
    import sys
    print(json.dumps(check(sys.argv[1]), indent=2))
