<p align="center">
  <img src="assets/branding/nuworld-icon.svg" width="144" alt="NuWorld">
</p>

<h1 align="center">CrashWOC: NuWorld NX</h1>

<p align="center">
  Native <b>Nintendo Switch</b> port of <i>Crash Bandicoot: The Wrath of Cortex</i><br>
  An unofficial homebrew port of <a href="https://github.com/denzi-gh/crashwoc-nuworld">CrashWOC: NuWorld</a> by denzi
</p>

<p align="center">
  <a href="https://github.com/UluP-Labs/crashwoc-nuworld-nx/releases/latest"><b>Download</b></a> ·
  <a href="docs/switch.md">Install guide</a> ·
  <a href="#performance">Performance</a> ·
  <a href="#credits">Credits</a> ·
  <a href="https://github.com/UluP-Labs/crashwoc-nuworld-nx/issues/new/choose">Report a bug</a>
</p>

<p align="center">
  <a href="https://github.com/UluP-Labs/crashwoc-nuworld-nx/releases"><img src="https://img.shields.io/github/v/release/UluP-Labs/crashwoc-nuworld-nx?style=flat-square&label=release" alt="release"></a>
  <img src="https://img.shields.io/badge/platform-Nintendo%20Switch-e60012?style=flat-square" alt="platform">
  <img src="https://img.shields.io/badge/license-GPL--3.0-0084ff?style=flat-square" alt="license">
</p>

## GAMEPLAY VIDEO: 



https://github.com/user-attachments/assets/a095fb78-bda8-4c96-8c1d-0de903e98bb3


---

The whole game runs on a Switch, start to end, docked and handheld. It is the same native code as the PC version of
NuWorld, which runs the game's own code rebuilt from the
[decompilation](https://github.com/denzi-gh/crashwoc-decomp-ps2), built here for the console. It is not an emulator.

**It contains no game data.** You need your own copy of the game and a Switch that runs homebrew (Atmosphère).

## Performance

- The whole game plays with the CPU at 1683 MHz (set with sys-clk), GPU and memory at their stock clocks: 60 fps in nearly every level, about 50 in the busiest (Crash and Burn, Compactor Reactor).
- Work on the game thread's speed goes on, to need less of an overclock (or none) in later versions.
- Saves and settings work. L3 + R3 opens the settings menu, with a cursor driven by the Joy-Con.
- Tested on a Switch 1 with the PAL v2.01 Platinum disc.

## Download and install

Get `NuWorld-Switch.zip` from the [latest release](https://github.com/UluP-Labs/crashwoc-nuworld-nx/releases/latest),
extract it to the root of your SD card, and follow the [install guide](docs/switch.md) (it also covers the forwarder, the overclock and the controls).

From 1.3 on, NuWorld can update itself: it asks on the first start (say no and the console never goes online), and
installs a new version from the title menu with **ZL** only after checking its signature. See [Updates](docs/switch.md#updates).

> [!IMPORTANT]
> Official downloads are only on this repository's [Releases page](https://github.com/UluP-Labs/crashwoc-nuworld-nx/releases). This project does not include or distribute any game files: you need your own copy of the game. Packages on third-party stores (for example NSZ files with the game already inside) are not made by UluP Labs, even if they use our name.

## Supported discs

| Region | Release | Version | Serial |
|---|---|---|---|
| PAL | Original | v1.03 | SLES-50386 |
| PAL | Platinum | v2.01 | SLES-50386 |
| USA | Original | v1.00 | SLUS-20238 |
| USA | Greatest Hits | v1.01 | SLUS-20238 |

## Credits

**NuWorld and the decompilation are the work of [denzi](https://github.com/denzi-gh) and its contributors.** Without
them this port would not exist. If you enjoy it, support them: star the
[NuWorld repository](https://github.com/denzi-gh/crashwoc-nuworld) and join their
[Discord](https://discord.gg/kmCPpW4KvJ). Problems with the PC version go to them.
Problems with the Switch version go to [this repository's issues](https://github.com/UluP-Labs/crashwoc-nuworld-nx/issues).

**Switch port:** [Manu](https://github.com/Emanuele110706) ([UluP Labs](https://github.com/UluP-Labs)), built together with
Claude (Anthropic's AI) and tested on a real Switch.

The documentation of the PC version is kept in [docs/pc.md](docs/pc.md). Third party credits are listed there too.

## License

GPL-3.0, see [LICENSE](LICENSE).






