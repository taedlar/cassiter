# Cassiter · Saltwake

A multiplayer text adventure built with [Mudmux](https://github.com/taedlar/mudmux)
and [LPCVM](https://github.com/taedlar/lpcvm). A ship is drifting toward
Saltwake's reef. Find three sparks, climb the beacon and bring it home.

## Play locally

On Linux, install Git, CMake 3.28+, Ninja, a C++20 toolchain, Flex 2.5+,
Bison 3.2+, OpenSSL development headers and Python 3. On Ubuntu 24.04 or
newer the build packages are available with

```sh
sudo apt install git cmake ninja-build build-essential flex bison libssl-dev python3
```

From the repository root, initialize the pinned submodules and build.
The first configure downloads spdlog, yaml-cpp and argparse from GitHub.

```sh
git submodule update --init --recursive
cmake -S . -B build -G Ninja
cmake --build build -j 4
python3 play.py
```

Open [Saltwake](http://127.0.0.1:8080/) in two tabs and choose different
names. Use port **8080** for both browser tabs. Port **4000** sends raw
game text for terminal clients such as `nc 127.0.0.1 4000`. Opening it in
Chrome produces `ERR_INVALID_HTTP_RESPONSE`. The page connects to the
WebSocket on port **4001** automatically. Ctrl+C stops the launcher.
All listeners use loopback. This is a local demo with plaintext connections.

Start with `talk`, `quest`, and `map`. Click a neighboring location or type
`n`, `e`, `s`, `w`, `u` or `d`. Try `search` in each room. Type `help` for more.

- Use `attack` and watch for a windup. Use `guard` to counter it. You can
  walk away, drink a tonic, or rest at the quay. Defeat costs up to one coin.
- Everyone in the room shares victory rewards. Beasts return after 20 seconds.
  Quest progress belongs to each character. Friends can share tonics.
- Use `say` locally, `shout` across the harbor, or `tell Fin hello` privately.
- Type `save` before leaving. Copy the displayed `resume` command and enter it
  at the next name prompt. Only explicit saves persist. Treat the code as
  private. Anyone with it can load that checkpoint. Files live in `saves/`.

## Build details

A recursive clone (`git clone --recurse-submodules`) also initializes the
dependencies. After changing branches or pulling submodule updates, rerun
`git submodule update --init --recursive` to match the parent repository.

CMake builds Mudmux and LPCVM from `libs/`. Git records their exact revisions.
Cassiter pins spdlog and argparse by commit, and Mudmux pins yaml-cpp.
If you previously built with sibling repositories, configure once with
`cmake --fresh -S . -B build -G Ninja` to clear old source paths.

Run the standalone server with `./build/cassiter 40123` from the repository
root. The argument is the TCP port. WebSocket uses the next port. Open
`web/index.html?port=40124` through a local static server for this example.

## Tests

With Node.js 22.15+ available as `node`, run

```sh
cmake --build build --target check
```

This starts a dedicated server on two free loopback ports, plays the quest
over TCP and WebSocket, verifies checkpoint restoration and stops the server.
The temporary save directory is separate from your characters. To run
against an existing fresh server instead, use `node tests/play.mjs 40123`
with its TCP port. Add `--save` to write and restore a checkpoint there.

## Extending Saltwake

- `mudlib/harbor.lpc` supplies routes, descriptions, dialogue, the bell
  solution, search results and quest hints. Restart to reload it.
- `src/script.cpp` calls LPC methods through a sandbox. Each takes an
  integer room number or progress mask and returns a string.
- `src/game.cpp` owns players, command parsing, encounters and checkpoints.
  Mudmux dispatches the hooks serially. Keep that ordering for the shared VM.
- `src/server.cpp` binds Mudmux hooks to the game. Both protocols carry
  line-oriented commands. The browser also receives `@state` lines that
  update its chart and character panel.
- `web/index.html` includes the client, styles and canvas artwork. It needs
  no external assets or package manager.
