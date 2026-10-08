# WP-0B-03: host-testable input mapping

This module maps configurable integer key control IDs and rectangular touch zones
to logical `spica_input_action_t` actions from the Gate 0B service contract.
The fixture IDs 100 and 200 are synthetic, **not GT-I5700 key codes**.
Touch zones use caller-provided coordinates; no event device, sysfs path or
touch protocol is assumed. Target adapters require physical bring-up evidence.

Behavior:

- Key down/up produces pressed/released actions; duplicate down and unmatched
  up are idempotent.
- Touch DOWN latches the first matching zone. MOVE does not change the held
  action, and UP releases it. Multi-touch is not represented.
- After `long_press_ms`, a held input emits a repeated logical event; if
  `repeat_ms` is nonzero, further events follow at that interval.
  A zero repeat interval means only one long-press event.
- A fixed-size 16-event queue returns `SPICA_ERR_AGAIN` when full. The caller
  can poll and retry without dropping due repeats.
- All time values are supplied monotonic milliseconds; backwards time is
  rejected.
- Replay lines use `MS KEY ID DOWN|UP`, `MS TOUCH DOWN|MOVE|UP X Y`
  or `MS TICK`, with `#` comments. The parser rejects invalid tokens
  and unsigned integer overflow.

Once the host test is committed, run `make -C apps/bike/input test`.
This is repository/host evidence only; it does not prove real device input.
