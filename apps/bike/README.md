# SpicaBike

This directory is reserved for the SpicaOS bike-computer application.

The implementation should not begin by pulling in a large UI or mapping framework. Bring-up order:

1. GPS service/API contract.
2. Ride-state and metrics engine.
3. GPX logger.
4. Framebuffer text dashboard.
5. GPX course loader.
6. Offline map renderer.
7. Elevation/course features.
8. Optional external sensor bridge.

See `../../docs/BIKE_COMPUTER.md` and P10 in `../../ROADMAP.md`.

The application must remain usable with GPS only. Modern BLE/ANT+ cycling sensors are optional extensions, not boot-time dependencies.
