# SpicaBike 320x480 dashboard (WP-1-03, partial)

A small allocation-free C99 RGB565 drawing layer built on the Gate 0B
renderer. The caller supplies normalized ride, GPS and battery facts and owns
the 320x480 pixel buffer. Nothing reads sysfs, opens devices, accesses a
network or writes a journal. This is a host-testable view, not a physical
GT-I5700 binding.

Current screen: prominent ground speed in km/h; two configurable panels
(distance, moving/elapsed time or average/maximum speed); explicit
recording/paused/error, GPS OK/no fix/stale, battery percentage/charging,
and TRIP METRICS versus SESSION ONLY (historical odometry is not inferred
after a recording restart). A sunlight option switches to a monochrome
high-contrast palette while keeping textual status labels.

Run: make -C apps/bike/dashboard test
Root make check also includes the new host dashboard tests.

Evidence during this WP: strict GCC and Clang C99 contract and pixel tests
passed locally. An equivalent local copy of the existing RGB565 renderer was
used for the pixel fixture, not a full GitHub checkout; Clang static analyzer
passed for dashboard source. Therefore the complete linked repository suite,
root make check and an ARM cross-build remain NOT RUN due to inaccessible
private checkout (DNS/network). GitHub Actions deliberately not run (quota).
No physical screen, buttons, GPS or phone microSD behavior has been tested.

Next: integrate real runtime snapshots and improve data-page flow after a
full checkout is available. WP-1-02 real-module integration remains pending
and independently PARTIAL.
