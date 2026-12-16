from collections import defaultdict, Counter
from evidence import require, table


def classification(x):
    full = (x['verdict'] == 'pass' and float(x['normal']) == 1 and
            x['attempted'] == x['conclusive'] == x['returned'] == x['memory_trials'] == '64'
            and x['budget'] == '0')
    flags = any(int(x[k]) for k in ('missed_reference', 'missed_object', 'invalid_reference', 'invalid_object'))
    require(x['full'] == str(int(full)), f'Incorrect full field {x["address"]}')
    require(x['eligible'] == str(int(full and not flags)), f'Incorrect eligibility {x["address"]}')
    if x['verdict'] == 'fail':
        return 'difference'
    return ('held' if flags else 'both clear') if full else 'limited'


def followups(z, ledger, hashes):
    flags = defaultdict(set)
    outcomes = defaultdict(list)
    candidates = {(a, t) for a, r in ledger.items() if r['grade8'] == 'full' for t in ('23', '38')}
    sides = 0
    for study in ('memory', 'cert'):
        waiting = candidates.copy()
        for version in ('baseline', 'current'):
            for r in table(z, study + '-' + version):
                a, t = key = r['address'], r['compiler']
                require(key in waiting, f'Unexpected {study} check {key}')
                waiting.remove(key)
                require((version == 'current') == (ledger[a]['inputs'] == 'updated'), f'Stale {study} row {key}')
                require(r['sha256'] == hashes[key], f'Digest mismatch {study} {key}')
                if study == 'memory':
                    require(r['checked_sides'] == '16' and r['all_normal'] == '1' and r['verdict'] == 'pass',
                            f'Incomplete memory check {key}')
                    sides += int(r['checked_sides'])
                    if int(r['flagged_sides']):
                        flags[a].add('8-input write hook')
                else:
                    status = classification(r)
                    outcomes[a].append(status)
                    if status == 'difference':
                        flags[a].add('64-input replay difference')
                    if int(r['invalid_reference']) or int(r['invalid_object']):
                        flags[a].add('noncanonical Boolean')
        require(not waiting, f'Missing {len(waiting)} {study} checks')
    for r in table(z, 'boolean-review/release-flags'):
        a = r['address']
        seeds = set(map(int, r['seeds'].split()))
        first = int(r['start'])
        require(a in ledger and len(seeds) == int(r['invalid']) == len(r['seeds'].split())
                and seeds <= set(range(first, first + int(r['count']))), f'Invalid flagged seed set {a}')
        if ledger[a][f"verdict_{r['lane']}_{r['count']}"] != 'full':
            continue
        flags[a].add('noncanonical Boolean')
        if int(r['raw_different']):
            flags[a].add('unequal Boolean bytes')
    supplemental = set()
    for version in ('baseline', 'current'):
        name = 'bool-' + version
        if name + '.csv' not in z.namelist():
            continue
        for r in table(z, name):
            a, t = r['address'], r['compiler']
            key = a, t, r['offset']
            window = {'0':'8', '200':'64'}[r['offset']]
            require(key not in supplemental and hashes[a, t] == r['sha256']
                    and (ledger[a]['inputs'] == 'updated') == (version == 'current')
                    and ledger[a][f'verdict_{t}_{window}'] == 'full', f'Invalid supplemental observation {key}')
            supplemental.add(key)
            if int(r['invalid_ref']) or int(r['invalid_obj']):
                flags[a].add('noncanonical Boolean')
            if int(r['unequal']):
                flags[a].add('unequal Boolean bytes')
    queue = {}
    unsupported = {}
    counts = Counter()
    for a, row in ledger.items():
        labels = outcomes.get(a, [])
        result = next((x for x in ('difference','limited','held','both clear') if x in labels), '')
        require(row['independent64'] == result, f'Independent result mismatch {a}: {result}')
        if result:
            counts[result] += 1
        if row['fixture'] == 'difference':
            flags[a].add('structured difference')
        recorded = set(filter(None, row['review_hold'].split(', ')))
        missing = recorded - flags.get(a, set())
        require(not (flags.get(a, set()) - recorded), f'Unreported flag {a}')
        if missing:
            require(not supplemental and missing <= {'noncanonical Boolean','unequal Boolean bytes'}, f'Review flags differ {a}')
            unsupported[a] = sorted(missing)
        if recorded:
            queue[a] = 'review'
        elif row['combined'] == 'full' and result == 'both clear' and row['object_exact'] == '-':
            queue[a] = 'compare bytes'
    totals = Counter(queue.values())
    for r in table(z, 'priority'):
        a = r['address']
        require(queue.pop(a, None) == r['class'] and ledger[a]['size'] == r['bytes']
                and ledger[a]['file'] == r['file'], f'Unexpected priority entry {a}')
    require(not queue, f'Missing {len(queue)} priority rows')
    return dict(supplemental=len(supplemental), unsupported_flags=unsupported, independent=counts, memory_sides=sides, queue=totals)


def retries(z, ledger, hashes):
    extended = defaultdict(list)
    seen = set()
    totals = Counter()
    for r in table(z, 'extended-time'):
        a, t = key = r['address'], r['compiler']
        require(key not in seen and hashes[key] == r['object_sha256'] and
                ledger[a]['verdict_' + t + '_64'] == 'cutoff' and (r['offset'],r['count']) == ('200','64'),
                f'Unexpected extended retry {key}')
        seen.add(key)
        outcome = 'cutoff' if int(r['budget']) else r['verdict']
        extended[a].append(t + ' ' + outcome)
        totals[outcome] += 1
    for a, row in ledger.items():
        require(sorted(extended.get(a, [])) == sorted(filter(None, row['longer_budget'].split(', '))),
                f'Incorrect retry listing {a}')
    def identity(r):
        return tuple(r[k] for k in ('address','compiler','offset','count','object_sha256'))
    pauses = Counter(map(identity, table(z, 'suspended')))
    resumed = Counter(map(identity, table(z, 'interrupted')))
    require(pauses == resumed and all(n == 1 for n in pauses.values()), 'Interrupted tests differ from suspensions')
    remaining = set(resumed)
    for name in ('window200', 'remaining64', 'supplement64'):
        for r in table(z, 'runs/' + name):
            key = identity(r)
            if key in remaining:
                require(not int(r['budget']), f'Unfinished retry {key}')
                remaining.remove(key)
    require(not remaining, 'Retry missing from original run tables')
    return dict(extended=totals, interrupted=len(resumed))
