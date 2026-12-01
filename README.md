# TimeStyle

**TimeStyle Moon** is a fork with two additional widgets. In the phone's
watchface settings, select **Moon Phase** under **Time & Date**, or **Last
Sleep / Time Awake** under **Health**. Both fit in the sidebar or bottom bar.

The moon icon draws the illuminated disk on a 23-pixel grid. It updates every
minute with the bright side pointing toward the Sun relative to your local
horizon. With Moon Phase enabled, the phone sends its position (or the city
chosen under Location) rounded to 0.1°. The watch keeps calculating offline
from the last position. Until the first fix it shows celestial north up.

The sleep widget reads the sleep total for the most recent day with data in
Pebble Health. The awake timer starts at the end of the main sleep, matching
the watch’s **Sleep Session** card. Pebble includes short afternoon naps in
the daily total. On a nap-only day the timer can use the last nap if the
visible intervals account for the day’s sleep. A long daytime sleep can
qualify as the main sleep. Times use the watch’s local timezone.

Between the two times, a small inverse-color badge shows time awake divided
by time asleep in tenths, with the decimal point implied. Two hours awake
after ten hours asleep reads `02` (0.2), and twelve hours awake after eight
hours asleep reads `15` (1.5). The badge shows `--` if either duration is
missing or sleep is zero.

The watchface saves the reading and keeps counting through midnight and days
without sleep. When only a historical total is available, it shows that
duration with `--` for the unknown wake time. While Pebble detects sleep the
awake timer also shows `--`.

This fork installs alongside the original TimeStyle and has its own
[settings page](https://master-ferrari.github.io/TimeStylePebble/).
Open the [TimeStyle Moon PBW](https://master-ferrari.github.io/TimeStylePebble/TimeStyle-Moon.pbw)
in the Pebble mobile app to install it.

A stylish, modern watchface for the Pebble watch.

<img src="appstore/banner-01.png" width="360" height="160">

Inspired by the visual language of the Timeline found on the Pebble Time, TimeStyle is designed as the “present” to complement the Timeline’s “past” and “future”.

* Readable: With more than 80% of the display area devoted to the time and 6 font options, TimeStyle is designed for readability in all conditions. Unlike most other Pebble faces, time text is displayed using antialiasing, achieved using palette swapping.
* Colorful: includes over 20 preset color schemes, and also supports custom colors using any color the Pebble Time can display&mdash;also supports saving, loading, and sharing custom presets!
* Configurable: TimeStyle features a wide variety of different complications, including step counts, sleep times, weather forecasts, the week number, seconds, the time in another time zone, the battery level, and more.
* Keeps you informed: TimeStyle automatically displays notifications when the battery is low or when your phone disconnects.
* Works in 30 different languages, more than any other Pebble face: English, French, German, Spanish, Italian, Dutch, Turkish, Czech, Slovak, Portuguese, Greek, Swedish, Polish, Romanian, Vietnamese, Catalan, Norwegian, Russian, Estonian, Basque, Finnish, Danish, Lithuanian, Slovenian, Hungarian, Croatian, Serbian, Irish, Latviann, and Ukrainian.

## Want to try it?

Download on the Pebble store at the link below:
<https://apps.repebble.com/55a5c024f4510f794c000071>

## Contributing

Want to contribute to TimeStyle? Have a look at [the various feature requests that are still outstanding](https://github.com/freakified/TimeStylePebble/issues?q=is%3Aopen+is%3Aissue) -- just comment on one if you're interested in working on it!
