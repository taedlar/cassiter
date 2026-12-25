# cassiter
A LPMud-genre virtual world system.

## Architecture
Cassiter uses the [mudmux](https://github.com/taedlar/mudmux.git) as
a MUD server's transport layer framework, and wire the event handling
hooks to a **mudlib** written in the [LPCVM](https://github.com/taedlar/lpcvm.git) LPC language.

The LPCVM allows extending capabilities of LPC language by registering native modules or **EFUNs**
to access operationss required for a MUD, such as sending messages to the user or interact with the virtual world.
