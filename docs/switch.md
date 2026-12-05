# NuWorld on Nintendo Switch (unofficial)

<p align="center">
  <img src="../assets/switch/ulupstudio.png" width="120" alt="UluP Labs">
</p>

An unofficial homebrew port of [CrashWOC: NuWorld](https://github.com/denzi-gh/crashwoc-nuworld) to the Nintendo
Switch, the same native code as the PC version, built for the console with devkitPro. It contains no game data: you
need your own copy of the game (see the [supported discs](../README.md)).

**NuWorld is the work of denzi and its contributors. If you enjoy it, support them:** star
[the original repository](https://github.com/denzi-gh/crashwoc-nuworld) and join their
[Discord](https://discord.gg/kmCPpW4KvJ). Please report Switch problems
[here](https://github.com/UluP-Labs/crashwoc-nuworld-nx/issues), not on their tracker.

## Status

- The whole game runs, start to end, with saves.
- Playable from start to end with only a CPU overclock (see below); the GPU stays at its stock clock. 60 fps in
  nearly every level; Crash and Burn and Compactor Reactor run at about 50 fps.
- Tested on a Switch 1 (Atmosphère) with the PAL v2.01 Platinum disc.

## What you need

- A Switch that runs homebrew (Atmosphère).
- A disc image of your own copy of the game (`.iso`, or `.bin` with its `.cue`).
- Recommended: [sys-clk](https://github.com/retronx-team/sys-clk) or a similar tool, to overclock.

## Install

1. Extract `NuWorld-Switch.zip` to the root of your SD card. It puts `NuWorld.nro` in `sdmc:/switch/NuWorld/` and the level previews in `sdmc:/switch/NuWorld/previews/`
   (NuWorld downloads them on PC; the Switch port does not, and its updater does not fetch them either). The previews are optional: without them the game shows the original pictures.
   Copying only `NuWorld.nro` also works.
2. Copy your disc image to `sdmc:/switch/NuWorld/import/` (create the folder).
3. Open the Homebrew Menu **from a game, holding R** (application mode), or use a [forwarder](#forwarder-optional). The album applet does not have enough
   memory.
4. Start NuWorld, press **Import** next to your disc image and wait until it reaches 100%. This takes a while and only
   happens once.
5. Press **Start game**.

## Forwarder (optional)

A forwarder puts NuWorld on the HOME menu. It starts the `.nro` as an application, with all the memory, so you no
longer need to hold R on a game. Build your own on your console, since a forwarder made on someone else's points to
their SD card's path and needs their keys:

- [sphaira](https://github.com/ITotalJustice/sphaira) (the homebrew menu can make forwarders), or
  [Switch-NSP-Forwarder](https://github.com/TooTallNate/switch-nsp-forwarder), both on the console.
- [NTON](https://github.com/rlaphoenix/nton) on a PC: `nton build "<SD>/switch/NuWorld/NuWorld.nro"`.

**sys-clk profiles follow the title ID.** A forwarder has its own title ID, so the overclock you set for hbmenu or for a
game does not apply to it: heavy levels (Arctic Antics, for example) then run at stock clocks and slow down. After
creating the forwarder, open it, then set the CPU and GPU clocks for it in sys-clk (see [Overclock](#overclock)).

Installing a forwarder means installing an unsigned NSP, which is up to you. Do not move or rename `NuWorld.nro`
afterwards, or the forwarder stops working; replacing it with a newer build at the same path is fine.

## Overclock

Set the CPU to **1683 MHz** for NuWorld in sys-clk and leave the GPU and the memory at their stock clocks: the whole
game plays like that. Most levels need less (1224-1326 MHz is enough for Arctic Antics; Crash and Burn runs at about
50 fps at 1428 MHz), but the busiest ones, like Compactor Reactor, still dip below 1683 MHz.

We are still working on the game thread's speed, to need less of an overclock (or none) in later versions.

The game's logic runs 60 steps a second; when a step takes longer than 1/60 of a second the game, as
on the PS2, waits for the next one and plays at half speed. At the stock 1020 MHz some sections (in Arctic Antics, for
one) take a little longer than that and slow down; at 1224 MHz they fit. The GPU draws those sections in about 12 ms
a frame at its stock handheld clock.

The full overclock, CPU **1785 MHz** and GPU **921 MHz**, is no longer needed, but it does no harm.

To see where a level's time goes, turn on **Debug > Performance overlay** in the debug menu (L3 + R3). Once a second
it shows the frames per second and the game's steps per second, the longest frame and game step of that second, how
long the main thread takes to draw and to swap (and where in its commands), how busy the game thread is, the GPU's
time for a frame and its costliest commands; every 5 seconds the same text goes to the log in `sdmc:/switch/NuWorld/`.
If the game slows down, a game step over 17 ms is the CPU; screenshots of the overlay or the log help with
performance reports.

## Updates

On the first start NuWorld asks whether it may look for updates. **If you say no, the console never goes online**
(you can change your mind in the debug menu, **Settings > Check for updates**). If you say yes, each start asks GitHub
for the newest release of this repository (`switch-vX.Y`); GitHub sees your IP address, as any website does, and nothing
else about you or your console is sent.

When a newer version is out, the title menu says so. Press **ZL** (the PS2's L2) and choose **UPDATE**: NuWorld downloads the new
`NuWorld.nro` into the folder of the running one, checks it, and only then replaces it, at the same path (so a
forwarder keeps working). Your saves and settings are not touched. When it is done, **Restart now** closes NuWorld and
asks the homebrew menu to start the new one; if that does not happen, start it yourself.

How the download is checked, before it can replace anything:

1. The connection is HTTPS to github.com, and the certificate must be valid (the console's own ssl service checks it
   against the authorities of the system). A console with a wrong date fails here.
2. Every release carries `NuWorld.nro.sig`, an Ed25519 signature made in the release workflow with a private key that
   only the repository's secrets hold. It covers the release tag, the file's size and its SHA-512, so it is no use for
   another file or for an older release. The matching public key is in the `.nro` (`src/platform/switch/update_key.h`).
3. The file must also be a Switch homebrew file (`NRO0` header).

If any of this fails, the download is deleted and the old `NuWorld.nro` stays as it was. The old file is moved to
`NuWorld.nro.old` for the moment of the swap and removed at the next start. Builds made without the key (anyone's
own build) look for updates but never install them.

A test build can pretend to be older than the newest release: run the workflow by hand with `port_version` set (for
example `1.2.9`), or configure with `-DNW_PORT_VERSION=1.2.9`.

## Controls

The game plays with the Joy-Con or a Pro Controller like on a PS2 pad. The first-time setup screen and the debug
menu take the controller as a mouse (left stick, A, right stick below), or the touchscreen in handheld mode.

| Buttons | Action |
|---|---|
| L3 + R3 | Open or close the debug menu (settings, level select, N. Hanced Movement) |
| Left stick | Move the menu cursor |
| A | Click |
| Right stick | Scroll |
| B | Close the menu |
| ZL on the title menu | Install a new version, when the menu says one is out ([Updates](#updates)) |

Names are entered with the game's own button grid, not the Switch keyboard.

## Known issues

- Crash and Burn and Compactor Reactor run at about 50 fps with the recommended overclock.
- The Discord and the feedback links do nothing on the Switch. The PC version's updater is replaced by the one in [Updates](#updates).

## Building

The [switch.yml](../.github/workflows/switch.yml) workflow builds `NuWorld.nro` on GitHub Actions on every push to
`main`, or from the Actions tab and download the `NuWorld-switch` artifact. To build locally you need devkitPro (devkitA64, libnx,
switch-mesa, switch-glad), Clang 22, Python 3.11+ and [sdl3-nx](https://github.com/nx-mod/sdl3-nx) (branch `switch-sdl3-deko3d`); the workflow lists
every step.

```sh
cmake -S . -B build/switch -G Ninja -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/Switch.cmake \
      -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/sdl3-nx
cmake --build build/switch
```

Every change for the console is behind `NW_SWITCH` (or `__SWITCH__`), so the PC build is unchanged. In short:

- The decompiled game code is built with Clang (`tools/nxcc.py`), the rest of NuWorld with devkitA64's GCC.
- The PS2 FPU's rounding (toward zero, denormals flushed) is set in the AArch64 FPCR instead of the x86 MXCSR.
- Game textures also get an RGBA8 copy with the palette applied and mipmaps, so the GPU filters them in hardware
  instead of the shader fetching every texel; uniforms and texture parameters are cached per program.
- The debug menu takes a cursor driven by the Joy-Con; the Switch keyboard is off.
- Files are replaced by removing the old one first (the SD card's FAT refuses to rename over a file).
- The updater (`src/platform/switch/update_nx.c`) is the only part that goes online: libcurl with mbedTLS
  (`dkp-pacman -S switch-curl`), the signature check in `src/updater/verify.c` and `tools/nxsign.py` on the release side.
  Setting it up once: `python3 tools/nxsign.py keygen`, the private key into the repository secret
  `NW_UPDATE_SIGNING_KEY`, the public key into `src/platform/switch/update_key.h`. Releases are tagged `switch-v` plus
  `NW_PORT_VERSION` of `cmake/switch.cmake`; the workflow refuses a tag that differs.

## Credits

- **NuWorld and the decompilation**: [denzi](https://github.com/denzi-gh) and the NuWorld contributors.
- **Switch port**: [Manu](https://github.com/Emanuele110706) ([UluP Labs](https://github.com/UluP-Labs)) together with Claude (Anthropic's AI): the code was
  written with Claude, and Manu drove the project, tested every build on real hardware and tracked down the problems
  with the logs.

## License

GPL-3.0, like NuWorld, see [LICENSE](../LICENSE). Not affiliated with Nintendo, Activision or Sony.
