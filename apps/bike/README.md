# SpicaBike

This directory is reserved for the SpicaOS bike-computer application.

The implementation should not begin by pulling in a large UI or mapping framework. Bring-up order:

1. GPS service/API contract and host replay.
2. Ride-state and metrics engine.
3. GPX logger.
4. Framebuffer text dashboard and physical-key navigation.
5. GPX course loader and course selection.
6. Offline map renderer and guidance.
7. Elevation/course features.
8. Settings, storage UX and direct appliance startup.
9. Physical GT-I5700 target adapters only after bring-up evidence exists.
10. Optional connectivity and external/built-in sensor expansion after the offline MVP.

See `../../docs/BIKE_COMPUTER.md` and Gate 1 in `../../ROADMAP.md`.

The application must remain usable with GPS only. Modern BLE/ANT+ cycling sensors are optional extensions, not boot-time dependencies.
