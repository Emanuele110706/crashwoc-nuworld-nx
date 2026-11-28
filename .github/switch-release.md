**Unofficial Nintendo Switch port of [CrashWOC: NuWorld](https://github.com/denzi-gh/crashwoc-nuworld)**, based on NuWorld 0.10.1 Beta.

The whole game runs from start to end on a Switch 1 with homebrew (Atmosphère), at 60 fps in nearly every level with the overclock below. Saves and settings work. It contains no game data: you import your own disc image on the first start.

**NuWorld is made by denzi and its contributors. Please support the original project:** [repository](https://github.com/denzi-gh/crashwoc-nuworld) and [Discord](https://discord.gg/kmCPpW4KvJ). Report Switch problems here, not on their tracker.

## Install
1. Copy `NuWorld.nro` to `sdmc:/switch/NuWorld/`.
2. Copy your disc image (PAL v1.03 / v2.01 or USA v1.00 / v1.01, `.iso` or `.bin` + `.cue`) to `sdmc:/switch/NuWorld/import/`.
3. Open the Homebrew Menu from a game holding **R** (or use a forwarder), start NuWorld, press **Import**, then **Start game**.

Recommended: CPU 1785 MHz and GPU 921 MHz with sys-clk. **L3 + R3** open the debug menu.

Full guide: [docs/switch.md](https://github.com/Emanuele110706/crashwoc-nuworld-nx/blob/main/docs/switch.md). Switch port by Manu ([UluP Studio](https://ulupstudio.com)) together with Claude (Anthropic's AI). GPL-3.0. Not affiliated with Nintendo, Activision or Sony.
