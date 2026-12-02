// An independent reference: SunCalc's phase and parallactic angle on a
// continuous sphere, compared pixel by pixel to the watch's integer raster.
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const sun = require('../src/pkjs/suncalc');
const outerRadius = 11.5, innerRadius = 9.5;

for (const day of [1, 5, 9, 13, 17, 21, 25, 29]) {
  for (const coords of [null, [48.7, 44.5], [-33.9, 151.2], [0, 0], [90, -180]]) {
    const date = new Date(Date.UTC(2026, 10, day, 17, 0));
    const packed = coords ? (Math.round(coords[0]*10 + 900) << 12) |
                             Math.round(coords[1]*10 + 1800) : -1;
    const grid = execFileSync(process.argv[2], [String(+date/1000), String(packed)],
                              { encoding: 'utf8' }).trim().split(/\r?\n/);
    const { fraction, angle } = sun.getMoonIllumination(date);
    const tilt = angle - (coords ? sun.getMoonPosition(date, ...coords).parallacticAngle : 0);
    const z = 2*fraction - 1, side = Math.sqrt(1 - z*z);
    let mismatch = 0;
    for (let y = -12; y <= 12; y++) for (let x = -12; x <= 12; x++) {
      const on = grid[y + 12][x + 12] === '#';
      const distanceSquared = x*x + y*y;
      if (distanceSquared > outerRadius**2) { assert(!on); continue; }
      if (distanceSquared > innerRadius**2) { assert(on); continue; }
      const depth = Math.sqrt(outerRadius**2 - distanceSquared);
      const lit = z*depth - side*(x*Math.sin(tilt) + y*Math.cos(tilt)) > 0;
      if (lit !== on) mismatch++;
    }
    assert(mismatch <= 5, `${date.toISOString()} ${coords}: ${mismatch} mismatched pixels`);
  }
}
console.log('Two-pixel moon rim and bright limb match the reference in all 40 cases.');

const location = require('../src/pkjs/location');
const moon = require('../src/pkjs/moon');
const pending = [], sent = [];
location.getPosition = (ok) => pending.push(ok);
global.Pebble = { sendAppMessage: (data, ok) => { sent.push(data.MoonLocation); ok(); } };
moon.update({ SettingWidget0ID: 9 }, false);
assert.equal(pending.length, 0);
const slots = { SettingBottomBarWidget2ID: 22 };
moon.update(slots, false);
moon.update(slots, true); // switching city before the first lookup returns
pending.shift()({ coords: { latitude: 10, longitude: 10 } });
assert.equal(sent.length, 0);
pending.shift()({ coords: { latitude: 0, longitude: 0 } });
assert.deepEqual(sent, [(900 << 12) | 1800]);
moon.update(slots, false);
assert.equal(pending.length, 0);
moon.update(slots, true);
moon.update({}, false); // removed while location was outstanding
pending.shift()({ coords: { latitude: 90, longitude: 180 } });
assert.equal(sent.length, 1);
