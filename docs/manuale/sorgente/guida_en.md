# Getting started

**Ali di Rame** (Copper Wings) is a flight simulator of the Italian front, from November 1917 to November 1918: thirty aircraft, a career, and a war that carries on without you.

The game is in Italian only for now. This guide covers what you need to fly, fight and find your way around.

| System | File | How to start |
|---|---|---|
| Windows 10 (1903+) and 11, 64-bit | `…-windows-x86_64.zip` | extract the whole folder, open `ali-di-rame.exe` |
| Debian 13 and derivatives, amd64 | `…_amd64.deb` | `sudo apt install ./ali-di-rame_…_amd64.deb` |
| Other x86-64 Linux | `…-linux-x86_64.tar.gz` | extract everything, run `./ali-di-rame` |

The Windows program isn't code-signed, so SmartScreen may warn you the first time.

## Your first flight

The game opens on the title page. At the bottom of the menu, left and right change the difficulty (*grado*): *allievo* (student) keeps you out of stalls and shows where to aim, *pilota* is in between, *guerra vera* (real war) is the default, *senza sconti* is harder. The physics never change.

**La scuola di volo** is the flight school: ten graded lessons with any aircraft, from taxiing to the pilot's licence. During a lesson `P` lets the instructor show you. The notes are in Italian, but flags and progress bar help.

For a mission, open **Un ordine di volo**: a desk with a flight order already filled in.

![The title page](titolo.png)

1. Up and down choose a line, left and right change it. Set **Aereo** to *Hanriot HD.1*, **Compito** to *Caccia al ricognitore* (hunt the spotter) and **Si incontrano** to *novellini* (novices).
2. Press `Enter`. You're in the cockpit, engine off.
3. Press `I` to have the propeller swung. Let the engine warm up, then `I` again to pull the chocks.
4. Hold `W` for full throttle. Keep straight with small taps of `A` and `D`.
5. When the tail comes up and the controls bite, pull gently with the **down arrow**.
6. `J` opens the map on your knee. The **full stop** speeds up time, the **comma** slows it down.
7. `L` hands over to the autopilot, which flies home and lands.

> Not sure what to do? `P` lets the autopilot carry out the whole order. Press it again to take over.

![The desk: map, aircraft and flight order](ordini.png)

# Keys

These are the defaults. You can change them under `F10`, page *Tastiera*.

| Key | In flight |
|---|---|
| arrows | stick (down pulls) |
| `A` `D`, `W` `S` | rudder, throttle |
| `Space`, `O` | fire; drop a bomb or fire rockets |
| `I`, `K` | start, then chocks away; ignition cut |
| mouse | look around; right button: look ahead |
| `Q` `E` `X` `Z`, `Shift` | look left, right, behind, up; instruments |
| `V` | change view |
| `T` | change seat (two-seaters, Caproni) |
| `C` | in the rear seat: camera or bombsight |
| `F6` `F7` | SPAD: radiator shutters; Camel: mixture |
| `F9` | X-ray view of your own hits |
| `Backspace` twice | bail out, where there's a parachute |
| `J` | map |
| `G`, then 1–7 | signals to your flight |
| `L`, `P` | fly home; autopilot |
| `N`, `H` | numbers on screen; key list |
| `Enter`, `Esc` | flight report; pause |

| Key | From the desk |
|---|---|
| `F1` | encyclopedia |
| `F2` | joystick and gamepad |
| `F3` | historical duels |
| `F4` | the register: every pilot, squadron and daily bulletin |
| `F5` | career |
| `F6` | loadout |
| `F7` | missions and mission editor |
| `F8` | flight school |
| `Esc` | title page |
| `F10`, `F11` | settings; full screen |
| `G` | free flight |

# Flying and fighting

- **Shoot late.** Get inside 100 metres, aim ahead of a crossing target, fire two-second bursts.
- **Jammed gun?** Keep the trigger held: the pilot works the crank. On the Phönix fighters the guns are out of reach.
- **Spin recovery:** throttle off, full rudder against the spin, stick slightly forward. When it stops, centre the rudder and pull out gently.
- **Against two-seaters** stay behind and below, where the observer can't fire without hitting his own tail.
- **Flak:** change something every ten seconds, whether heading, height or speed.
- **Fire:** ignition off, sideslip, land at once. A burning tank can burst in under a minute, and a half-empty one goes sooner than a full one. The same goes for the aircraft you hit.
- **Before a crash landing** switch the ignition off, and come in as flat as you can.
- **Mountains** are solid. The altimeter counts from the plain, so on the Asiago plateau 1,000 metres can mean 100 under your wheels. Climb early, and keep to one side of a valley so you have room to turn.
- **Dead engine:** nose down first. Every 100 metres of height is worth about 700 metres of ground.
- **Armoured cars** lead and close some Italian columns. Ordinary bullets bounce off the sides; the thin roof gives way only up close, in a steep dive. A light bomb next to one usually does it. Their guns can't point straight up.
- **Hospitals** carry a red cross on the roof. They aren't targets.

## Know your aircraft

| Aircraft | In one line |
|---|---|
| Hanriot HD.1 | turns tightly and forgives a lot; start here |
| Nieuport 11 | old and slow; the drum is changed by hand; carries rockets |
| Nieuport 27 | climbs and turns well, but almost anyone can run from it; carries rockets |
| SPAD VII, XIII | fast divers that don't turn; watch the radiator, and on the XIII the gears |
| Sopwith Camel | out-turns everyone, especially to the right; spins if you overdo it |
| Albatros D.III (Oef.) | attack from above, one pass, climb away; the lower wing flutters in a dive |
| Albatros D.V | German; heavy hands, two guns; the lower wing shakes from 290 km/h and breaks beyond 330 |
| DFW C.V | big, docile German two-seater; a claw brake halves the landing run |
| Aviatik D.I | climbs superbly; until mid-July 1918 hard pull-outs rip the ribs |
| Phönix D.I, D.II | the I is unbreakable but sluggish; the II is quicker and more fragile |
| SAML S.2, Brandenburg C.I | steady two-seaters for photography, spotting and bombs |
| Pomilio PE | fast, climbs well; never yank it out of a dive, and spare the engine |
| SIA 7B | quick, with weak wing roots: a hard pull above 190 km/h can take both wings off |
| SAVOIA-Pomilio SP.3 | pusher; the gunner sits in front, so guard your tail; land it gently |
| Ansaldo SVA 5 | alone, fast and far: takes photographs, drops bombs, doesn't dogfight |
| Bristol F.2b | two seats, flown like a fighter, with a Lewis covering your back |
| R.E.8 | slow and steady, no water to lose; keep your speed up on approach |
| UFAG C.I, Phönix C.I | one fast and delicate, one slow and rock-steady; both carry parachutes |
| Caproni Ca.3 | three engines, four men; gets home on two |
| Brandenburg, night version | flies only in the dark; `F5` for landing lights |
| AEG G.IV, Gotha G.IV | twin-engined night bombers, three men; hold your speed if an engine stops |
| Voisin | lands informers behind the lines at night; `F6` engages the silencer, which overheats |
| Macchi M.5 | flying boat from Venice; past 90 km/h pull, or it stays stuck to the water |
| Brandenburg W.18 | its rival from Trieste: a touch slower, climbs well |
| Lohner L | two men side by side, from Parenzo; hunts submarines at 100 km/h. Bank gently, and ease it off the water |

# Career, missions, joystick

**Career** (`F5`). You join a real squadron on a real day as a wingman and work your way up to flight leader and commander. `Tab` turns the pages, `Enter` flies, `D` skips a day, `W` a week. In the workshop (*Officina*) every aircraft has its own hours and patches. As commander you decide whether the squadron pushes, saves its strength, stays on the ground or trains.

**Missions** (`F7`). Fourteen come with the game: four make up the *Solstizio* campaign of June 1918, six the *Vittorio Veneto* campaign, from 27 October to three in the afternoon of 4 November. `N` starts a new mission, `M` edits or copies one, `F5` test-flies it, `E` exports it. Drop a mission file on the window to import it.

**Joystick** (`F2`). There are 35 ready-made profiles, including the Thrustmaster TCA Sidestick Airbus Edition. They were written from documentation and haven't been tried on real hardware yet. `G` starts a guided setup, one control at a time. `P` opens the profile archive.

**Your files** are in `~/.local/share/melchior/ali-di-rame/` on Linux and `%APPDATA%\melchior\ali-di-rame\` on Windows. If a mod stops the game from starting, run `ali-di-rame --senza-mod`.

![The mission editor, and the squadron workshop](editor_carta.png,carriera_officina.png)

The game is free software under the GNU GPL 3.0. Source code, research notes and issue tracker: [github.com/Indr1d-C0ld/Ali-di-Rame](https://github.com/Indr1d-C0ld/Ali-di-Rame).
