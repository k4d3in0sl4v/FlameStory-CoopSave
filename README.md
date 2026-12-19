![Flame Story · CoopSave](docs/cover.png)

<div align="center">

<a href="https://github.com/k4d3in0sl4v/FlameStory-COOP">COOP</a> &nbsp; / &nbsp; <a href="https://github.com/k4d3in0sl4v/FlameStory-CoopHub">CoopHub</a> &nbsp; / &nbsp; <b>CoopSave</b> &nbsp; / &nbsp; <a href="https://github.com/k4d3in0sl4v/FlameStory-CoopChaos">CoopChaos</a>

</div>

# Flame Story · CoopSave

Load the host’s world, regroup at a save point and share waypoints with other players.

**[Download all four mods](https://github.com/k4d3in0sl4v/FlameStory-COOP/raw/refs/heads/main/downloads/FlameStory-Suite-0.3.zip)** &nbsp; · &nbsp; [CoopSave only](https://github.com/k4d3in0sl4v/FlameStory-CoopSave/raw/refs/heads/main/downloads/FlameStory-CoopSave.zip) &nbsp; · &nbsp; [Checksums](downloads/SHA256SUMS.txt)

> **Compatibility** · Windows x86 · Flame Story 1.7 · SA:COOP 0.3.5 · Protocol 67

## Installation

For a first installation, choose **Download all four mods**. Use the individual ZIP to update this component. The menu requires MoonLoader with Lua 5.1 and all three modules installed together — CoopHub, CoopSave and CoopChaos.

Close the game, back up the files you’ll replace and extract the ZIP into the folder containing `gta-sa.exe` on every PC.

## Using CoopSave

- Press **F6** to open the save menu with the default controls. The host initiates a shared world load.
- Use **CoopHub** to bring the group back to the last known manual save location. Moving the group there keeps the current mission state.
- Save manually before quitting. Network updates do not copy the host’s save into each guest’s personal slots.

## Check the connection

Look for `Ready, channel 248` in `CoopSave/status.log`. If the channel is busy, check whether a second copy of the module is running.

---

[Game files](install/) · [Source code](src/) · [Original release archive](archive/)
