const fs = require('node:fs');
const assert = require('node:assert/strict');
const dir = process.argv[2] || 'out/perf';
const [header, ...lines] = fs.readFileSync(dir + '/frames.csv', 'utf8').trim().split(/\r?\n/);
const fields = header.split(',');
const stages = fields.slice(3, 10);
const groups = new Map();
for (const line of lines) {
    const values = line.split(',');
    const row = Object.fromEntries(fields.map((key, i) => [key, key === 'level' ? values[i] : Number(values[i])]));
    const id = row.size + row.level;
    if (!groups.has(id)) groups.set(id, []);
    const rows = groups.get(id);
    assert.equal(row.run, rows.length + 1);
    for (const key of fields.slice(3)) assert.ok(row[key] >= 0, id + key);
    for (const key of fields.slice(10)) if (rows.length) assert.equal(row[key], rows[0][key], id + key);
    assert.ok(Math.abs(row.frame - stages.slice(1).reduce((s, k) => s + row[k], 0)) < 0.00001);
    assert.ok(row.valid > 0 && row.valid <= row.size ** 2 && row.covered <= row.tested);
    assert.equal(row.shaded, row.level === 'A' ? 0 : row.covered - row.rejected);
    assert.equal(row.samples, row.level >= 'F' ? row.valid * 16 : 0);
    for (const [key, level] of Object.entries({shadow:'E', geometry:'F', ao:'F', blur:'G'}))
        assert.equal(row[key] > 0, row.level >= level, id + key);
    rows.push(row);
}

const counts = groups.get('800A').length;
const summary = ['size,level,n,stage,mean_ms,median_ms,p95_ms,share_pct'];
const features = ['size,level,n,mean_ms,delta_ms,growth_pct,coverage_pct,fill_pct,reject_pct,overdraw'];
const fmt = n => n.toFixed(4);
let previous;
for (const id of ['800A','800B','800C','800D','800E','800F','800G','400G','1200G','1600G','2000G']) {
    const rows = groups.get(id);
    assert.equal(rows?.length, counts, id);
    const r = rows[0];
    if (r.size === 800) assert.equal(r.valid, groups.get('800A')[0].valid);
    const mean = key => rows.reduce((sum, row) => sum + row[key], 0) / counts;
    const total = mean('frame');
    for (const key of stages) {
        const v = rows.map(row => row[key]).sort((a,b) => a-b);
        const median = (v[Math.floor((counts-1)/2)] + v[Math.floor(counts/2)]) / 2;
        const p95 = v[Math.ceil(counts*0.95)-1];
        summary.push([r.size, r.level, counts, key, ...[mean(key), median, p95, 100*mean(key)/total].map(fmt)].join(','));
    }
    const delta = r.size === 800 && previous ? [fmt(total-previous), fmt(100*(total/previous-1))] : ['',''];
    features.push([r.size, r.level, counts, fmt(total), ...delta,
        ...[100*r.valid/r.size**2, 100*r.covered/r.tested, 100*r.rejected/r.covered, r.covered/r.valid].map(fmt)].join(','));
    previous = total;
}
assert.equal(groups.size, 11);
fs.writeFileSync(dir + '/passes.csv', summary.join('\n') + '\n');
fs.writeFileSync(dir + '/experiments.csv', features.join('\n') + '\n');
console.log(features.join('\n'));
