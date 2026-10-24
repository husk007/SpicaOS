# SpicaBike service boundary

This package defines the small hardware-facing contracts used by SpicaBike. Domain code should depend on these interfaces rather than Linux device paths or Samsung-specific behavior.

The current contracts cover clock, storage, display, logical input, battery/power and GPS. `spica_services_start_all()` starts services in dependency order and rolls back already-started services if a later start fails. `spica_services_stop_all()` stops them in reverse order.

Common result semantics:

- `SPICA_ERR_NOT_STARTED`: a service operation was requested before start.
- `SPICA_ERR_UNAVAILABLE`: the adapter knows the service is unavailable.
- `SPICA_ERR_INVALID`: invalid arguments or an incomplete service table.
- `SPICA_ERR_IO`: adapter I/O failure.
- `SPICA_ERR_AGAIN`: no event/data is available yet, or a bounded simulator queue is full.
- `SPICA_ERR_END`: no more GPS fixes are currently queued in the host replay; the caller may enqueue more.

The host simulator is deterministic and uses bounded eight-slot FIFO queues. Fully queued *unconsumed* events still return `SPICA_ERR_AGAIN` on push. Once input or GPS events have been polled, a subsequent push reclaims consumed slots (preserving pending FIFO order), allowing long incremental SpicaBike replays without a reset, heap allocation or dropped data. The GPS `SPICA_ERR_END` result means the queue is empty **now**, not that future pushes are forbidden. It deliberately contains no guessed GT-I5700 device nodes, sysfs paths or key codes. Real target adapters belong to WP-0B-08 after physical bring-up records the required device evidence.

Run the package test with:

```sh
make -C apps/bike/services test
```

The test compiles with C99, warnings-as-errors and pedantic diagnostics, then exercises lifecycle rollback, clock/storage/power state, input replay, GPS replay and display presentation without phone hardware.
