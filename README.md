# cassiter
A LPMud-genre virtual world system.

## Architecture
Cassiter uses the [mudmux](https://github.com/taedlar/mudmux.git) as
a MUD server's transport layer framework, and wire the event handling
hooks to a mudlib written in the [LPCVM](https://github.com/taedlar/lpcvm.git) LPC language.
