# Tipsy

![Tipsy: count your drinks, right on the Desktop](docs/hero.png)

**Counts your standard drinks and estimates your blood alcohol, right on the
Desktop**, natively on [Renku OS](https://github.com/RenkuOS/Source) (a fork of Haiku), with
packages built for [VitruvianOS](https://v-os.dev) (V\OS), a BeOS-like OS based on Linux.

Press **+** for each drink. Tipsy shows a rough estimate of your blood alcohol, what
that level usually feels like, and how long until it is back to zero. Drag it out
of its window by the small handle and it stays on the Desktop as a replicant,
working even when the app is closed. It is meant for fun: **it cannot tell whether
you are fit to drive.**

> **[Download Tipsy 0.1.0](https://github.com/idumych/Tipsy/releases/tag/v0.1.0)** for Renku OS and VitruvianOS
>
> - Renku OS: `pkgman install ./tipsy-0.1.0-1-x86_64.hpkg` (`tipsy-0.1.0-1-arm64.hpkg` on ARM)
> - VitruvianOS 0.7: `sudo apt install ./tipsy_0.1.0-1_amd64.deb` (`tipsy_0.1.0-1_arm64.deb` on ARM)
>
> [Status](#status) says what has been tested.

## Where it comes from

Tipsy is based on [SoberUp](https://github.com/kevincon/SoberUp), a Pebble watch
app. It takes SoberUp's estimate (the Widmark formula with SoberUp's body-water and
metabolism figures) and its table of effects, under SoberUp's MIT licence. The
interface is new, written in C++ against the BeAPI, and follows the
[Haiku Human Interface Guidelines](https://www.haiku-os.org/community/getting-involved/designing/).
Tipsy is **not affiliated with or endorsed by** SoberUp or its authors.

Where it differs from SoberUp:
- SoberUp swaps the sexes (its settings code gives women the men's figures and
  men the women's); Tipsy uses the right ones.
- Weight in kilograms (the default) or pounds.
- Some effects are reworded ("Call for help" instead of "Call 911").

## Features

- **Drink counter:** **+** and **−** buttons, the + and - keys, and a Drinks menu.
  Start over clears the count.
- **Estimate:** blood alcohol, the effect it usually brings, and the time left
  until zero; it updates every second. The count resets itself once the
  estimate reaches zero.
- **Desktop replicant:** drag the handle at the bottom right onto the Desktop. It
  survives restarts, works with the app closed, and shows the same count as the
  window. Right-click it for the drink commands, Settings… and Open Tipsy.
- **Settings:** weight (kilograms or pounds) and sex. Changes apply at once.
- **First start:** a short notice to accept before using it.

## Screenshots

Taken in VMs: the first three on Renku OS (hrev60072+3340, x86_64), the last on
VitruvianOS 0.7.0 (amd64).

| | |
|---|---|
| ![The Tipsy window and a replicant on the Desktop](docs/screenshots/desktop.png) | ![The Settings window](docs/screenshots/settings.png) |
| **Window and replicant**: the replicant on the Desktop, left, shows the same count | **Settings**: weight in kilograms or pounds, and sex |
| ![The replicant's context menu](docs/screenshots/replicant-menu.png) | ![Tipsy and its replicant on VitruvianOS](docs/screenshots/vos-desktop.png) |
| **Replicant menu**: right-click the replicant | **VitruvianOS**: the window and a replicant on its Desktop |

## Status

| Part | State |
|---|---|
| Estimate (`src/core/`) | 54 checks pass on the host (`make test`) |
| Window, settings, first-start notice | Works on Renku OS x86_64: tested in a VM |
| Desktop replicant | Works on Renku OS x86_64: dragged out, used with the app closed, kept across a Tracker restart and a reboot, removed; About and Settings… from it work |
| `.hpkg` package, x86_64 | Built on Renku OS x86_64; installs; upgrading or uninstalling it with a replicant on the Desktop did not crash Tracker |
| `.hpkg` package, arm64 | Cross-built on Linux; installs and runs on Renku OS arm64 (build00125, emulated in QEMU): window, settings, replicant used with the app closed and kept across a Tracker restart |
| `.deb` package for VitruvianOS, amd64 | Built in CI (`deb.yml`); installs and runs on VitruvianOS 0.7.0 in a VM: window, settings, replicant used with the app closed, Open Tipsy from it |
| `.deb` package for VitruvianOS, arm64 | Built in CI; installs and runs on VitruvianOS 0.7.0 arm64 (emulated in QEMU): window and drink count |

**Known limits:** the estimate is a rough average for an adult; food, medicine,
health and how fast you drink all change the real figure. After uninstalling,
replicants already on the Desktop keep running until Tracker restarts, then
disappear quietly.

## Platforms

| Platform | State |
|---|---|
| Renku OS x86_64 | Works (see Status) |
| Renku OS arm64 | Works, tested on emulated arm64 (see Status) |
| VitruvianOS amd64 | Works, replicant included (see Status) |
| VitruvianOS arm64 | Runs, tested on emulated arm64 (see Status) |
| Linux | Not planned: the point of Tipsy is its Desktop replicant, which needs Tracker's Desktop |

## Building

On Renku OS x86_64, with `gcc`, `make` and `haiku_devel` installed:

```sh
make                              # ./Tipsy
make test                         # unit tests of the estimate (also on Linux)
sh packaging/build-hpkg.sh        # tipsy-<version>-<revision>-x86_64.hpkg
```

The arm64 `.hpkg` is cross-built on Linux against Renku's arm64 packages:

```sh
sh tools/haiku-arm64/make-sysroot.sh ~/.cache/haiku-arm64   # once
. ~/.cache/haiku-arm64/env.sh && sh packaging/build-hpkg-arm64.sh
```

The VitruvianOS `.deb`s are built by the `deb` workflow (`gh workflow run deb.yml`).

On Linux, `sh tools/haiku-typecheck.sh` checks the interface code against Haiku's
headers without building it.

## How it's built

- `src/core/` is the estimate, plain C++ with no BeAPI, tested on any host.
- `src/ui/` is the interface. `TipsyView` is both the window's contents and the
  replicant: Tracker loads it from the app's own binary. On VitruvianOS that binary
  is linked as a shared object that also runs (like V\OS's own Clock), because Linux
  won't load an ordinary executable as an add-on.
- The window and every replicant share one settings file
  (`~/config/settings/Tipsy_settings`) and reread it when it changes, so they
  show the same count.

## Licence

MIT, see [LICENSE](LICENSE). © 2026 the Tipsy contributors. The estimate and the
table of effects come from SoberUp, © 2014 AlumniLikeTurtles, MIT licence.
