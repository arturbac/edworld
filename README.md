# edworld

A d3d11 proxy for Elite Dangerous that fixes the panel of a hyperspace jump being charged: the right superpower
emblem in place of the wrong one the game shows for the Federation, the Empire and the Alliance (read from the
panel's own text), the independents' phoenix in gold, and the destination's factions listed under the panel. Both
ride the panel when the cockpit camera swings. With Elite Help Tool it also tells EHT's overlay where the cockpit
panels are on screen.

![The jump panel with edworld: a Federation destination (left), an independent one (right)](doc/images/jump-panel.jpg)

Left, a Federation destination: its emblem drawn by edworld in place of the wrong one the game shows. Right, an
independent one: the phoenix in gold. Under each panel the destination's factions by influence, the controlling one
starred, with the trend at the last tick and their states.

## Clouds

![The sky of a planet with a thin atmosphere, under the clouds of edworld](doc/images/clouds.jpg)

Version 1.2.0 puts clouds over the planets with an atmosphere you land on, which the game leaves without any:
seen from orbit, on the way down through them and from the ground. They have depth, you fly through them, and they drift with the wind. They are on by default: `clouds_volume = 0` in the ini gives a flat layer
for a weaker graphics card, `clouds = 0` turns them off, and they are only in your picture. See [Clouds](doc/users.md#clouds).

The clouds follow the atmosphere: edworld tells its kind from how the game draws it, and each of the
15 kinds on landable planets gets its own layer, cover and tint from the physics of its typical planet (a thin neon or
helium atmosphere only a haze). Large planets that turn fast get cyclones with spiral arms and a clear eye, as many and
as large as the planet's size, its day and its atmosphere allow. A video: https://youtu.be/_mVhSVoFirw

The clouds have weather: overcast and clear regions, a deck under the star on a planet that turns
slowly, bands by latitude on a faster one. Their lumps follow the thickness of the cloud layer, weak ones low and flat,
strong ones towering, and each kind's clouds have a colour of their own.

![A methane world's cloud deck under the star, seen from the ground](doc/images/clouds-weather.jpg)

There is an aurora over the night side of a planet whose atmosphere's kind is known: an oval
of thin, tall curtains of rays around its magnetic pole, in the colours of its gas, brightening and dancing in
substorms. How stormy follows the time, the same for every player. Seen from orbit and from the ground; `aurora = 0`
turns it off. Its settings: [Clouds](doc/users.md#clouds) and, every one, [settings.md](doc/settings.md).

![Auroras from the ground: a neon world's orange curtains (left), an argon-rich world's violet ones (right)](doc/images/aurora.jpg)

It snows under the clouds of ammonia and methane worlds, where their own gas condenses at
the planet's cold: on foot outdoors, and in a ship or an SRV in the air, crystals fall near you as fast as the gravity
and the thin air let, glint as they turn towards the star, and further off make a grey haze. `snow = 0` turns it off;
[doc/clouds.md](doc/clouds.md#snow) says where and how much.

How the clouds follow the physics, and where to look for cyclones: [doc/clouds.md](doc/clouds.md). The aurora, its colours and how often each shows: [doc/auroras.md](doc/auroras.md).

## Navballs

![Navballs beside the radar: the target's direction from the front (left) and from behind (right)](doc/images/navballs.jpg)

Version 1.1.0-beta.1 added two spheres beside the radar that show where the selected target is, larger and easier to
read than the game's compass. The left one is the sphere seen from the front, as the game's compass shows it, with
the angles above it (`UP`/`DN`, `LT`/`RT`). The right one is the same direction seen from behind, from the left and
from above, with the ship's nose marked and how far the target is off it (`OFF`); in a planet's gravity well, with
the planet targeted, it gives the nose's angle below the horizon, `PUSH DOWN` / `PULL UP` towards a 45° dive, and
the altitude. The direction is read off the game's own compass; the spheres are drawn in the HUD's plane, held to
the compass and to the speed readout, so they move with the cockpit.

Version 1.1.0-beta.2 adds the approach view: with the target low under the wings near a pad, the left sphere shows it
from above (`FWD`/`AFT`, `LT`/`RT`) and the right one a dome standing on it with the ship a point on the dome (in space
the whole sphere, the base a gridded plane, green with the ship over it and red under it), meant to let you come down to a pad
on the spheres alone.

Version 1.1.0-beta.3 reads the compass the game's update of 2026-10-20 brought (a cyan dot on an orange compass),
in the game's own colours and in any EDHM theme.

Version 1.1.0 adds the pad's plane: after the tower gives a pad, the right sphere shows the pads' plane
as a disc coloured by the ship's tilt to it, with the pad's mark at orbital outposts, flat on a planet, and each pad
by its number at carriers.

The spheres held their places in the Kestrel, the Anaconda, the Panther Clipper Mk II, the Mandalay, the Type-8,
the Type-11 Prospector, the Federal Corvette and the Nomad.
I need testers who fly other ships: install
edworld (`doc/users.md`), then for each ship send me, in an [issue](https://github.com/arturbac/edworld/issues), the
ship's type, a screenshot with both spheres and edworld's logs (`edworld.log` and `edworld.draw.log`, or the
`edworld_eht` ones). The logs record
where each sphere was placed and how large (`compass: the left sphere's centre at ...`), which is what I need to
place them right in every cockpit. `compass = 0` in the ini turns the navballs off.

Measured at 9000×2160, checked in a window at 2560×1440 and 1920×1080 too; at a lower resolution the compass reads coarser. See the warning in `doc/users.md`.

- Players: [doc/users.md](doc/users.md): what it shows, which dll, install (through edloader, alone, with EHT),
  settings, checking it works, after a verification of the game's files, removing it.
- What it costs: [doc/performance.md](doc/performance.md): the clouds' and the aurora's GPU time a frame in the game
  and in the bench, the render thread's cost of a draw.

Version 1.2.1 ([CHANGELOG.md](CHANGELOG.md)). Observing is read-only: every hook calls the game's call through
unchanged; edworld adds to what the game draws the jump panel's emblem and list, the navballs (the game's own
compass hidden), the clouds, the aurora, the snow and its name in a corner. edworld runs on its own as
the game's `d3d11.dll`, passing the calls on to one other d3d11 mod (`next`), or through
[edloader](https://github.com/arturbac/edloader) together with several; the release zip carries edloader in its
`edloader` folder. Checked in the game: alone in front of EDHM; through edloader with EDHM; through edloader with
EDHM and EDVR 0.18.0 (EDHM listed before EDVR) for the jump panel. The navballs are checked through edloader with
EDHM, not yet with EDVR. The clouds, the aurora and the snow are checked in the game under Proton on two accounts,
through edloader with EDHM. MIT licence (LICENSE).

## Credits

edworld builds on the work of the [EDVR unofficial patch](https://github.com/characterecho-sean/edvr-unofficial-patch)
team (MIT): the proxy chaining discipline, the shader hash and EDVR's decode of the cockpit panels' constant buffers
and instance records. It also uses
[Dear ImGui](https://github.com/ocornut/imgui) (MIT), the emblems of
[EDAssets](https://github.com/Venefilyn/EDAssets) (MIT; artwork of Frontier Developments) and the
[Noto Sans Mono](https://github.com/notofonts/latin-greek-cyrillic) font (SIL OFL 1.1). What comes from where,
file by file, with the licence texts: `NOTICE`.

Build and test (Linux, clang-cl and wine): edplugin_common cloned into `edplugin_common/` on the commit
`edplugin_common.commit` pins, `MSVC_ROOT` naming an MSVC SDK as msvc-wine lays it out, the first configure
fetching its libraries through CPM (or `-DCPM_SOURCE_CACHE=<a filled cache> -DFETCHCONTENT_FULLY_DISCONNECTED=ON`);
then `cmake --preset edworld-release`, `cmake --build build/edworld-release` and
`EDWORLD_WINEPREFIX=<a wine prefix> tools/test.sh build/edworld-release <scratch dir>` (the script's head says the rest).
