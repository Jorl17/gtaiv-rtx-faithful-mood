# GTA IV RTX: Faithful Mood

<sub>Ray-traced Liberty City, closer to the mood of the original game.</sub>

![The docks at sunrise, three times from the same spot: faithful GTA IV, normal RTX, and this repository](docs/pictures/docks-07h-sun.jpg)

A mod for the [GTA IV RTX mod](https://github.com/xoxor4d/gta4-rtx). It tries to recreate the mood of the original GTA IV with RTX graphics, at every hour and in every weather, outdoors and indoors.

## Comparisons

From left to right: faithful GTA IV, normal RTX, and this repository.

### Morning

**6:00, clear**
![Coast road at 6:00](docs/pictures/coast-road-06h-sun.jpg)

**7:00, sun**
![Autumn street at 7:00](docs/pictures/autumn-street-07h-sun.jpg)

**9:00, sun, under the tracks**
![Under the tracks at 9:00](docs/pictures/under-the-tracks-09h-sun.jpg)

### Day

**12:00, sun**
![Bridge at 12:00](docs/pictures/bridge-12h-sun.jpg)

![Towers at 12:00](docs/pictures/towers-12h-sun.jpg)

**12:00, clouds**
![Pier at 12:00 with clouds](docs/pictures/pier-12h-clouds.jpg)

**12:00, rain**
![Street at 12:00 in the rain](docs/pictures/street-12h-rain.jpg)

### Evening

**17:00, sun**
![Suburb at 17:00](docs/pictures/suburb-17h-sun.jpg)

**17:00, into the sun**
![Into the sun at 17:00](docs/pictures/into-the-sun-17h.jpg)

**18:00, sun**
![Docks at 18:00](docs/pictures/docks-18h-sun.jpg)

![Railway at 18:00](docs/pictures/railway-18h-sun.jpg)

**20:00, sun**
![Bridge at 20:00](docs/pictures/bridge-20h-sun.jpg)

![Pier at 20:00](docs/pictures/pier-20h-sun.jpg)

**21:00, clear**
![Suburb at 21:00](docs/pictures/suburb-21h-sun.jpg)

### Night, rain and fog

**22:00, rain**
![Avenue at 22:00 in the rain](docs/pictures/avenue-22h-rain.jpg)

![Railway crossing at 22:00 in the rain](docs/pictures/railway-crossing-22h-rain.jpg)

**0:00, drizzle**
![Waterfront at midnight in drizzle](docs/pictures/waterfront-00h-drizzle.jpg)

**0:00, clear, under the tracks**
![Under the tracks at midnight](docs/pictures/under-the-tracks-00h-clear.jpg)

**19:00, fog**
![Bridge at 19:00 in fog](docs/pictures/bridge-19h-fog.jpg)

**In a tunnel, 18:00**
![Tunnel at 18:00](docs/pictures/tunnel-18h-sun.jpg)

## Interiors

Work in progress. We are adjusting every interior in the same way. The ones that we have so far are included.

## Install

You need GTA IV with the [RTX mod](https://github.com/xoxor4d/gta4-rtx) 1.8.0, started once, and the free Build Tools for Visual Studio 2022:

```powershell
winget install Microsoft.VisualStudio.2022.BuildTools --override "--passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

Download `gtaiv-rtx-faithful-mood.zip` from the [latest release](https://github.com/Jorl17/gtaiv-rtx-faithful-mood/releases/latest), unpack it, close the game and double-click **`Install.cmd`**. It adds the mod to your existing install: it gets the changed RTX mod from [our fork](https://github.com/Jorl17/gta4-rtx), builds it, copies everything into the game and sets the settings below. It keeps a copy of every file that it replaces, and puts them back if the install fails. **`Uninstall.cmd`** also puts them back, and keeps the settings that you changed since.

## RTX settings

The installer sets these:

| File | Setting | Value |
|---|---|---|
| `rtx.conf` | `rtx.skyMode` | `0` |
| `rtx.conf` | `rtx.rayreconstruction.preset` | `5` |
| `rtx.conf` | `rtx.volumetrics.enableTemporalResampling` | `False` |
| `rtx.conf` | `rtx.wet.albedoDarkening` | `0` |
| `rtx.conf` | `rtx.wet.puddleDarkening` | `1` |
| `rtx_comp\comp_settings.toml` | `timecycle_use_remix_atmos_system` | `false` |
| `rtx_comp\comp_settings.toml` | `timecycle_skylight_max_offset_bad_weather` | `0.00` |
| `rtx_comp\comp_settings.toml` | `gta_rmptfx_litsprite_alpha_scalar` | `0.40` |
| `rtx_comp\comp_settings.toml` | `gta_rmptfx_litsprite_unlit` | `false` |

In the RTX menu, switch on DLSS with Ray Reconstruction.

## Other GTA IV mods by me

- [No Fake F8](https://github.com/Jorl17/gtaiv-no-fake-f8) stops the game from pressing F8 by itself while you play with a controller.
- [Radio Volume](https://github.com/Jorl17/gtaiv-radio-volume) changes the volume of the car radio with two keys.
- [QuickGPS, my custom fork](https://github.com/Jorl17/QuickGPS/tree/route-after-phone-call), opens a quick GPS menu when you hold a key. My version also sets a route after a phone call. The original is by [Darjjj](https://github.com/Darjjj/QuickGPS).
