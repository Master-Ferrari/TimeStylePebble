var location = require('./location');
var requestId = 0;
var busy = false;
var lastSent = 0;

// Use the slots acknowledged by the watch. This also discovers a Moon
// widget already enabled before the upgrade, without opening settings.
function update(settings, force) {
  var active = Object.keys(settings || {}).some(function (key) {
    return /^Setting(?:BottomBar)?Widget[0-5]ID$/.test(key) && Number(settings[key]) === 22;
  });
  if (!active) {
    requestId++;
    busy = false;
    lastSent = 0;
    return;
  }
  if (!force && (busy || (lastSent && Date.now() - lastSent < 15 * 60000))) return;

  var id = ++requestId;
  busy = true;
  function finished() {
    if (id === requestId) busy = false;
  }
  location.getPosition(function (pos) {
    if (id !== requestId) return;
    var lat = pos.coords.latitude, lon = pos.coords.longitude;
    if (typeof lat !== 'number' || typeof lon !== 'number' || !isFinite(lat) ||
        !isFinite(lon) || Math.abs(lat) > 90 || Math.abs(lon) > 180) {
      finished();
      return;
    }
    var packed = ((Math.round(lat * 10) + 900) << 12) | (Math.round(lon * 10) + 1800);
    function send(retries) {
      if (id !== requestId) return;
      Pebble.sendAppMessage({ MoonLocation: packed }, function () {
        if (id === requestId) lastSent = Date.now();
        finished();
      }, function () {
        if (retries) setTimeout(function () { send(retries - 1); }, 1500);
        else finished();
      });
    }
    send(2);
  }, finished);
}

module.exports.update = update;
