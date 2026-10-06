# SpicaBike GPS/NMEA service

This package implements the host-testable GPS adapter for `WP-0B-02`.

The adapter consumes a generic byte source and binds to the Gate 0B `spica_gps_service_t` interface. It does not open a device node, assume a Samsung GPS library, or encode any GT-I5700-specific path. A future target adapter may provide the byte source only after physical bring-up records the real protocol/path.

Supported NMEA inputs:

- RMC from any two-character talker ID (for example `GP` or `GN`) for UTC date/time, position, speed over ground, course and active/void status;
- GGA for position, altitude and NMEA fix quality;
- standard NMEA XOR checksum validation and CR/LF stream framing.

Malformed checksums/fields and overlong frames return `SPICA_ERR_INVALID`. Unsupported but valid NMEA sentences are ignored. RMC `V` status and GGA quality 0 produce an explicit invalid fix rather than reusing an old fix as valid. When no fresh supported sentence arrives past the configured monotonic timeout, the last snapshot is emitted once with `stale=true`; staleness does not pretend the underlying fix was physically revalidated.

The parser uses fixed-size buffers, performs no runtime allocation, and is intended to remain cheap enough for the ARMv6 target.

Run the deterministic host replay tests with:

```sh
make -C apps/bike/gps test
```

The fixture is synthetic/public test data. Passing these tests is parser/service evidence only, not evidence that GPS works on a physical GT-I5700.
