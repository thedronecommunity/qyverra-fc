# Attic

Code kept because it is useful to read, not because it runs.

## wifi_ctrl.h

An earlier control path: a WiFi access point plus a raw UDP socket on port 4210,
taking a packed 10 byte control packet.

**The current sketch does not include this file and does not use UDP.** Control
moved to WebSocket on port 81 with a different packet layout, which is what
`tools/ground_station.py` and the browser UI both speak. See
[docs/protocol.md](../docs/protocol.md) for what is actually on the wire.

It is here because the UDP path is simpler to read than the WebSocket one, and
because someone building a custom link may want the smaller packet format as a
starting point. If you wire it back up, expect to reconcile the two packet
layouts yourself, and delete this note when you do.
