# The Adventures of Sparky and Leo for the Nintendo 64

The Unreal Engine game [Sparky and Leo](../../Documents/Unreal_Projects/Sparky_and_Leo), ported to the
N64 with [libdragon](https://github.com/DragonMinded/libdragon) and
[Tiny3D](https://github.com/HailToDodongo/tiny3d), and finished: the Unreal version stopped at chapter
9 with *to be continued... in chapter 10, The Laser Trap*; this one plays the book to its last page,
and then goes on for a whole second part, **The Singularity**: 24 chapters in all, with go-kart races,
a monster truck, a rocket fighter, a bazooka, intergalactic emergencies and a hole in space eating the
galaxy. It runs on real hardware from a SummerCart64 (or any flashcart), and in ares. No Expansion Pak
needed (about 2 MB of RAM in use in the biggest chapter).

Sparky, a genius cat rocket scientist from the Catnip Sector, and Leo, the most extraordinary average
person in the galaxy:

1. **Space Cats Unite**: Cranberry Plasma, where only the high-hatted may trade. Eight blocks of
   styrofoam (the hat tower, the velcro party hall, round the great hat hall, the sinking lily pads,
   the floating plasma rocks and on up over the village, jelly hill, the blobs' isle), a hat that is
   aesthetically pleasing and mechanically brilliant, a plaza full of hungry blobs to see off, the
   drive part and the supplies, and back to the ship.
2. **Revelations and Reflections**: Chinatown, years ago. Three fight tickets, up on the rooftops
   with the gangs who took them; then five rounds in the cage, and Meatball, who leaps, slams out
   shockwaves, and calls his friends in.
3. **Pirates!**: Captain Crotch Sniffer attacks. Ground-pound six boarding pods off the hull (twice
   each) as pirates keep pouring out of them, under laser fire; beat the First Mate; then run for the
   cockpit and the hyperspace jump.
4. **Crisis and Repair**: oxygen draining, gravity failing, floors icing over. Weld seven conduits
   (two over a long drop, in the coolant shaft), throw the stowaways out of the engine room, and
   mend the climate module before the air runs out.
5. **Fluffer-Nutter**: five moonberries, then sneak (hold Z) up on a very shy furry friend, three
   times, jumpier each time; and pirates between you and the ship.
6. **Fluffernutter's Revenge**: play as transformed Fluffernutter against five waves of pirates and
   the Captain (and his pistol).
7. **The Labyrinth of Time**: rifts, a gravity distortion, wormholes, a broken clock, a tower that's
   only there for seventeen seconds, six time shards.
8. **Riddles of the Ancients**: four trials: quantum tiles, the princess's wraiths, six riddles, and
   the leap; then the shapeshifting Guardian.
9. **Another Dimension**: energy sprites, the crystal spire, beams of light, the crystal gauntlet,
   the shadows' island, the temple.
10. **The Laser Trap** (new): caught by a giant laser and locked in a cell on a hidden space station.
    Rewire the lock while Leo argues with the guard about soup and Fluffernutter deals with the field
    generator; get past the mechanical guards, find four access cards (up the crate stack, and all
    round the energy core), and face Professor Whiskertron, Sparky's old mentor, on his bridge, with
    a question between each of his shapes (a wrong answer heals him). Switch off the trap. Then run.

**Part two: The Singularity** (new)

11. **The Purrsia Grand Prix**: the laser fried the drive; the prize is a quantum core. A go-kart race,
    five laps, Leo in the sidecar throwing soup. Only a win will do.
12. **Distress Call**: an intergalactic emergency. Colony Seven's asteroid is breaking up under a
    meteor storm: fight the space mites off eight colonists' rescue beacons, along walkways that
    aren't all there any more, then clear the shuttle pad, in ten minutes.
13. **Monster Truck Mayhem**: the junk moon's Crushdome. Flatten twenty junkers in a monster truck
    built from scrap, then the Crusher himself.
14. **Bazooka Bay**: the pirate port. Find the bazooka, blow up nine harbour cannons and the three
    guarding Captain Crotch Sniffer's engines, fight the Bosun for the keys, and get to his
    starfighter before the gunpowder goes up.
15. **Rocket Run**: sixty rings, tighter and tighter, right round the Tuna Nebula's asteroid belt,
    against the clock; and three dogfights on the way.
16. **Event Horizon**: the wreckage at the singularity's edge, in low gravity, with its pull dragging
    at you: five ancient stabilizer cores.
17. **The Comet Cup**: a race on ice, over a bridge, against Turbo Tabby and Meatball.
18. **Emergency on Nebula Nine**: a city falling into the singularity. Twelve citizens, three at a time
    in the back of the truck, to the evacuation rocket, under falling meteors; then a crane with legs.
19. **The Dog Star Armada**: a dogfight with the pirate fighters, then their flagship.
20. **The Professor's Redemption**: Whiskertron's robots have gone rogue. The bazooka, six stabilizer
    parts, holding the robots off while he builds it, and Guard Unit Prime.
21. **Singularity Speedway**: a floating track round a neutron star; every lap charges the stabilizer.
    The Captain races too (and doesn't race fair).
22. **Monster Mash**: the Captain's forty-ton Mega Sniffer, and its shield generators, against the
    monster truck.
23. **Into the Singularity**: down the gravity well through sixty rings, its pull dragging you in, and
    things it swallowed coming after you.
24. **The Heart of Everything**: the way in, falling to bits; the Null, a hunger older than the stars,
    and its shield orbs; four anchors and the stabilizer, before it all comes down. Then soup, for
    everyone.

```bash
make                 # sparkyleo.z64
make run             # in ares (~/ares)
make upload          # onto a SummerCart64's SD card over USB (sc64deployer), in "/N64 ROMS"
make upload-run      # or straight into the cart's RAM, booting into it (for `sc64deployer debug`)
```

Needs `N64_INST` pointing at the libdragon toolchain (`/opt/libdragon`), Tiny3D in `~/tiny3d` (or
`T3D_DIR=`), and Python 3 with numpy, scipy and Pillow for the asset generators (the audio takes a
few minutes the first time).

## Controls

The Unreal version's N64 pad mapping:

| | |
|---|---|
| move | stick (or D-pad), relative to the camera |
| jump (again in the air: somersault) | A |
| swipe / talk / weld (hold); in the air: pounce | B |
| in the air: ground pound; held with A: backflip (standing) or long jump (running) | Z |
| sneak (chapter 5) | hold Z on the ground |
| camera: turn 45 degrees / zoom | C-Left, C-Right / C-Up, C-Down |
| recentre the camera | R or L |
| pause | Start |

### Vehicles and the bazooka (part two)

| | kart, truck | rocket |
|---|---|---|
| steer | stick | stick (up dives, as a plane's) |
| gas / boost | A | A (boost, while the meter lasts: rings fill it) |
| brake, reverse | B | |
| fire | Z: a rocket, when the launcher has some (item boxes, crates) | B: lasers; Z: a missile |
| hop | R | |
| look to the side | C-Left / C-Right | C-Left / C-Right |

Leo rides along at the gun (in the kart's sidecar, the truck's bed, the rocket's back seat) and fires
at whatever's in front. On foot, a bazooka (picked up in chapters 14, 20 and 24) fires with B while it
has rockets; whoever picks it up carries it, Leo too.

### Two players

Press Start on pad 2 at the title to join (or switch **2 PLAYERS** on in the title's menu). Starting
a game then asks **who's who**: each player moves between Sparky and Leo with their own stick, and A
settles it. The pause menu's **P1: SPARKY  P2: LEO** line swaps them over at any time. Joining
in the middle of a chapter works too (as Leo, to begin with); switch **2 PLAYERS** off in the pause
menu to hand Leo back to the computer. Sparky plays as above. Leo has no cat moves but holds his own:

| | |
|---|---|
| move | stick (or D-pad), relative to his camera |
| jump (again in the air: a flailing second jump) | A |
| swing the soup can / talk | B |
| belly flop (in the air) | Z |
| sneak | hold Z on the ground |
| camera: turn 45 degrees / zoom | C-Left, C-Right / C-Up, C-Down |
| recentre the camera | R |
| poof, back to Sparky's side | L |
| pause | Start |

With two players Sparky's L works the same way, the other way round: it takes him to Leo's side (R
still recentres his camera). Knocked out, Sparky chooses with L where to come back: at the
checkpoint, or beside Leo.

Each player has their own half of the screen (player 1 on top) and their own camera, so Leo's free to
go off by himself; L brings him back, and so does falling off the world. He has his own five paws;
knocked out, he's back three seconds later. Only Sparky has the nine lives. Enemies go
after whichever of them is nearer, the pirates' and the station's lasers aim at either, and Leo
picks up catnip and everything else for the team (a fish heals whoever eats it, checkpoints heal
both). He can stomp heads, belly-flop the boarding pods off the hull, and go through wormholes.

In part two's races and flights (the karts and the rockets) each has a vehicle of their own, and half
the screen: Leo's is the yellow one, driven with the same controls as Sparky's. They're a team: either
of them crossing the line first wins the race, and either of them going through a ring counts. In the
rockets, L brings either of them to the other's side. The monster truck they share, and the whole screen:
Sparky's player drives, Leo's is at the gun (the stick swings it round, B throws soup, R points it
ahead again).

Leo joins Sparky in every chapter: where the story already has him tagging along, his player takes
him over; where he's somewhere else (on the turret, at his post, the kid at the cage), a Leo to play
comes along, and the story's Leo goes with him, so the chapter's script still finds him
(chapter 2's ending is a word with the kid: whoever's Sparky goes up to Leo and presses B).

Jump at a velcro wall (the fuzzy pink ones) to stick to it; A again leaps off, wall to wall. Land on
enemies' heads to stomp them (not the red prickly blobs, though: ground-pound those); a ground
pound hits harder. The big ones take a moment to shake off a hit before the next does any good.
Walk into an ambush and a ring of light shuts till everything in it is beaten. Platforms crumble,
blink in and out, or only appear for a while after a switch is stepped on. Sparky has 5 paws of health and 9 lives
(he's a cat): every 15 catnip restores a paw, every 50 is a life. A Rumble Pak rumbles.

The title's menu has NEW GAME, the chapter select (any chapter reached) and the music. Progress,
the music setting, and each chapter's records (the most catnip found, and the fastest time) are kept
in the cartridge's EEPROM.

## What's new on the N64

- **Chapter 10**, The Laser Trap: a new world, the station's mechanical guards, laser tripwires and
  force-field doors, Professor Whiskertron as a three-phase boss, new textures
  (`tools/make_textures_more.py`), two new music tracks and five new sounds
  (`tools/make_audio_more.py`), and a proper ending.
- **Records**: each chapter's best catnip count and time, shown on the chapter select ("NEW
  RECORD!" when you beat one).
- **A blob shadow** under Sparky, for judging jumps (the Unreal version had none).
- **Lighting that falls on the characters**: people and props are tinted by the level's lamps and
  sun where they stand; round things (heads, cans, towers, tree trunks) are smooth-shaded.
- **Sharper textures**: the 128x128 originals at 64x64 in 16 colours (CI4), four times the detail
  of a 32x32 in the same 2 KB of texture memory.
- **Part two**, chapters 11 to 24 (above): vehicles (go-karts with rivals driven by the computer, a
  monster truck, a rocket fighter), a bazooka, rocket turrets, shield orbs, the pirate armada, meteor
  storms, the singularity's pull, four new bosses, new textures (`tools/make_textures_part2.py`),
  six new music tracks and six new sounds (`tools/make_audio_part2.py`), an engine that revs. Saves
  from the first ten chapters carry over.
- **Rounded models**, as the N64's own were: characters, vehicles and props built from smooth-shaded
  rounded blocks, eggs and balls instead of flat-shaded boxes (round towers, domes and tyres too),
  at about the same frame rate.
- **Two players**: one's Sparky, one's Leo, with half the screen each (above).
- **Leo's own voice** (`tools/make_audio_leo.py`), when he's hurt, falls or is knocked out.
- **Longer, harder levels**: new areas, courses to jump along (`course.c`), ambushes (`arena.c`), new
  enemies (gunners, drones, prickly blobs, brutes), bosses with more to them, and more to find in
  every chapter.
- **Rumble Pak** support (on both pads).

## How it's put together

The game runs in the Unreal version's own space (centimetres, X forward, Y right, Z up), so its levels
and tuning came over number for number; only the renderer converts to Tiny3D's. Everything is
generated: no art files.

| | |
|---|---|
| `levels.c` | the ten chapters' worlds: Levels.cpp's builder calls (blocks, slabs, cylinders, ramps, lamps, glows, actors), line for line, and chapter 10 |
| `world.c` | the level geometry: built once every lamp is known, each face cut up only as finely as its light needs, in chunks culled by the view and the fog (faces of two shapes in one plane, which would flicker, are left out or drawn 3 cm proud); and the collision shapes and their queries (floors, walls, ceilings, rays) |
| `mesh.c` | FRetroMesh: quads, grids, boxes, prisms, spheres, diamonds, and the rounded shapes (smooth-shaded superellipsoids: rounded boxes, eggs, tyres), with the light baked into vertex colours, packed into Tiny3D batches |
| `body.c` | UCharacterMovementComponent: walking and falling, acceleration, friction, braking, air control, jump hold, step-ups, launches |
| `player.c` | Sparky's moves |
| `camera.c` | the cameras, Sparky's and Leo's: every line of sight starts at the character (never inside anything); something in the way, they tilt up over it, then pull in, then swing round it |
| `coop.c` | Leo, when somebody's playing him: his moves, his paws, going back to Sparky, and who enemies and hazards care about; when the screen's split |
| `arena.c`, `course.c` | ambushes (waves of enemies, from a string of letters), and runs of platforms to jump along, from tables |
| `ride.c` | part two's vehicles: kart, truck and rocket handling, Leo at the gun, their camera and models |
| `race.c` | race tracks from waypoints, the computer's rival karts, laps, places, boost pads, item boxes |
| `space.c` | rings, asteroids, pirate fighters and their flagship |
| `weapons.c` | shots and explosions, the bazooka, junk cars to crush, the singularity's pull |
| `levels2.c`, `chapters2.c` | part two's worlds and scripts |
| `rig.c` | every character from rigid parts, animated in code (CreatureRig.cpp), with a lighter far version of each, all one piece. The parts are rounded off, N64-style: soft, smooth-shaded blocks, round heads, ball eyes, each only as finely divided as its size warrants |
| `enemy.c` | the enemies' state machines (Enemy.cpp), the robot guards and the Professor |
| `actors.c` | pickups, people, Leo tagging along, platforms, hazards, checkpoints, goals, conduits, pods, the pirate ship, wormholes, the quantum tiles, force-field doors, effects |
| `tools/sim/` | the game's own logic built for a PC, with a bot that plays it: whether every chapter can be finished, and how long and hard it is (`make -C tools/sim && tools/sim/run.sh 1 2 3`) |
| `game.c`, `chapters.c`, `story.c` | the game mode: states, dialog, menus, and every chapter's script and words |
| `hud.c`, `render.c` | the HUD (the pixel font, the pixel-art portraits, choosing who's who) and the frame, or both halves of it (the sky, the world, things, glows) |
| `tools/` | the Unreal version's texture and audio generators, chapter 10's and Leo's voice |

### Dev builds

```bash
make DEV_CHAPTER=3               # boot straight into chapter 3 (logs the frame rate and timings)
make DEV_CHAPTER=3 DEV_STORY=1   # ... from its story pages
make DEV_CHAPTER=1 DEV_AUTO=1    # Sparky wanders, jumps and swipes by himself (2: welds; 3: climbs velcro)
make DEV_SPAWN=3400,-200,60      # start there (as the Unreal version's -Spawn=)
make DEV_CHAPTER=2 DEV_WAVE=3    # straight to Meatball (chapter 6: the Captain)
make DEV_CHAPTER=8 DEV_KEYS=3    # the Guardian (chapter 10, DEV_KEYS=2: both access cards); DEV_BERRIES=3: chapter 5's sneaking; DEV_HAT=1; DEV_GOD=1
make DEV_CHAPTER=24 DEV_KEYS=1   # part two: straight to the boss (13, 19, 20, 24)
make DEV_CHAPTER=11 DEV_AUTO=1   # in a vehicle, DEV_AUTO drives: round the track, through the rings, at the beacons
make DEV_CAM=0,-20,820           # hold the camera at that yaw, pitch and distance
make DEV_PRESS=1                 # press A every 1.2 s (menus, story pages, dialog)
make DEV_COOP=1                  # two players, Leo played by the computer through pad 2 (2: Leo stands still); DEV_SWAP=1: player 1 is Leo
make DEV_CAMCHECK=1              # log how often a camera's view of its character is blocked, or too close to see anything
make DEV_LINEUP=1                # the character models three at a time in front of the camera (1..6; 7..12: their far versions)
make DEV_BOXY=1                  # the models as plain boxes again (to compare what the rounding costs)
make DEV_ZCHECK=1                # log the level's faces that share a plane (world.c settles them; this lists any left)
make DEV_SHOTS=3,8               # screenshots at those seconds, out through the log:
python3 tools/shots.py ares.log shots/   # ... back into PNGs
```

These log over ISViewer (ares prints it, as long as it isn't paused for being in the background).
Remove `build/src` when switching flags.
