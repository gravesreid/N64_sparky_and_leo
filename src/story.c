// The words, adapted from "The Adventures of Sparky and Leo" (as the Unreal version's Story.h
// had them). Each chapter opens with a few story pages, plays, and closes with more. Chapter 10
// is the book's last, which the Unreal version left "to be continued".

#include "game.h"

#define L(w, t) { WHO_##w, t }
#define N(a) (int)(sizeof(a) / sizeof(a[0]))

static const line_t i1[] = {
    L(NONE, "Sparky, the genius cat with an IQ that could rival the top scientists on Earth, tapped his paw against the control panel of his meticulously crafted spaceship."),
    L(NONE, "Beside him, Leopold - or Leo, as he preferred - slouched in his seat. Leo was the epitome of average, unremarkable in every way, except for his friendship with a cat rocket scientist."),
    L(SPARKY, "Leo, I hate to say it, but the atom crunch drive 6000 is on the fritz. And I'm almost out of cat food."),
    L(LEO, "Do we have to stop somewhere?"),
    L(SPARKY, "Indeed. We'll make our way to the Cranberry Plasma system. I've heard it's a bit sketchy, but they have the parts we need."),
};
static const line_t o1[] = {
    L(NONE, "Before they left, they were invited to a grand feast, where Sparky was asked to give a speech. He spoke of unity, creativity, and the importance of embracing differences, leaving the crowd in a contemplative silence."),
    L(LEO, "You know, Sparky, I may be average, but with you, life is anything but."),
    L(NONE, "Sparky purred. With the ship repaired and stocked, they set course for their next adventure, forever changed by the people of Cranberry Plasma and their odd yet endearing customs."),
};
static const line_t i2[] = {
    L(LEO, "You know, Sparky, today got me thinking about the meaning of life and all. Why do we do what we do?"),
    L(SPARKY, "Ah, the meaning of life. For me, it's about discovery, innovation, and the pursuit of knowledge."),
    L(LEO, "You remember how we met, don't you, Sparky? You were a cage fighter, the toughest cat in all the land."),
    L(SPARKY, "Ah, yes. Those were dark days, but they were necessary for my survival. I was hiding, you see."),
};
static const line_t o2[] = {
    L(LEO, "Hiding? From what?"),
    L(SPARKY, "I suppose it's time I told you the truth, Leo. I'm not from Earth. I'm from the Catnip Sector, about 500 light-years from here."),
    L(LEO, "You're... you're an alien?"),
    L(SPARKY, "In a manner of speaking, yes. I came to study Earth's inhabitants, but I was discovered. The cage fights gave me a way to blend in."),
    L(SPARKY, "You, Leo, are the most extraordinary average person I've ever met."),
    L(LEO, "And you, Sparky, are the most extraordinary cat, or alien, or whatever you are. I wouldn't trade our adventures for anything."),
};
static const line_t i3[] = {
    L(NONE, "The ship's alarms blared, jolting both Sparky and Leo from their contemplative moment."),
    L(SPARKY, "We've got company."),
    L(LEO, "Oh good, I could go for a cup of tea with a stranger."),
    L(SPARKY, "Not the good kind of company. Pirates. The most feared and despised creature in the galaxy commands them: Captain Crotch Sniffer, from the Butt Licking Sector."),
    L(SPARKY, "Leo, you must man the guns. I couldn't find a gun system that didn't need opposable thumbs. It's up to you. I'll deal with the boarders!"),
};
static const line_t o3[] = {
    L(NONE, "The pirate ship fired one last shot, narrowly missing them as they disappeared into hyperspace."),
    L(LEO, "We made it."),
    L(SPARKY, "Yes... but where are we?"),
    L(NONE, "They were lost, but they were alive. Together, they would face whatever awaited them in this unknown region of space."),
};
static const line_t i4[] = {
    L(NONE, "After the thrilling escape from the pirates, Sparky felt the need for a quick cat bath and some soothing catnip."),
    L(SPARKY, "Leo, I need you to man the controls. Keep an eye on things, would you?"),
    L(LEO, "Sure thing, Sparky! I'll keep everything ship-shape!"),
    L(NONE, "Sparky drifted into a light sleep... until the harsh sound of the ship's alarms shattered his peaceful slumber."),
};
static const line_t o4[] = {
    L(NONE, "With a triumphant purr, he reconnected the last wire, and the module hummed back to life. The alarms ceased their wailing."),
    L(SPARKY, "We did it, Leo. We're safe."),
    L(LEO, "Thanks to you, Sparky. I don't know what I would have done without you."),
    L(NONE, "They had survived another crisis, and their bond had grown even stronger. Their adventure was far from over..."),
};
static const line_t i5[] = {
    L(NONE, "With the ship repaired and once again spaceworthy, Sparky and Leo set their sights on a new destination. The unknown regions of space were full of uncharted planets."),
    L(NONE, "They soon found themselves orbiting a lush, green planet teeming with life. Its primitive society intrigued Sparky, while Leo was drawn to the natural beauty of the landscape."),
    L(LEO, "Sparky, look at it! It's so green! Can we land? Please?"),
    L(SPARKY, "For scientific purposes, Leo. Strictly scientific."),
};
static const line_t o5[] = {
    L(NONE, "The days that followed were tense. Sparky's instincts were constantly at odds with his friendship with Leo."),
    L(NONE, "But in the end they found a compromise, and with Fluffernutter safely onboard, they bid farewell to the green planet and its people."),
    L(NONE, "They were a team, bound by friendship and shared experiences. They had even navigated the complexities of interspecies relationships."),
};
static const line_t i6[] = {
    L(NONE, "As Sparky and Leo continued their journey through the unknown regions of space, they revelled in the camaraderie, excitement, and endless possibilities before them."),
    L(SPARKY, "Something's not right, Leo."),
    L(LEO, "What is it, Sparky?"),
    L(SPARKY, "It's the pirates! They've followed us through hyperspace!"),
    L(NONE, "Outnumbered and outgunned, Sparky and Leo's ship was soon overwhelmed. They were boarded, their defences breached..."),
};
static const line_t o6[] = {
    L(NONE, "They continued on their journey, knowing that they had faced one of the greatest threats in the galaxy and emerged victorious."),
    L(NONE, "Thanks to Fluffernutter, their team was stronger than ever. One thing was certain: even the smallest among them could make a big difference."),
};
static const line_t i7[] = {
    L(NONE, "Their adventures led them to a part of the galaxy marked as uncharted and forbidden by many spacefaring civilizations: the Labyrinth of Time."),
    L(NONE, "A cosmic anomaly, a maze-like region of space filled with gravitational distortions, wormholes, and temporal rifts, where time itself twists and folds."),
    L(LEO, "Being the most average person ever, I'd like to say I'm a little apprehensive."),
    L(SPARKY, "Noted. We're going in."),
};
static const line_t o7[] = {
    L(NONE, "Inside the Labyrinth they encountered visions of their pasts and possible futures, and echoes of themselves from parallel timelines."),
    L(NONE, "The Labyrinth of Time awaited, and Sparky, Leo, and Fluffernutter were ready to answer its call."),
};
static const line_t i8[] = {
    L(NONE, "As they ventured deeper into the Labyrinth, they stumbled upon a chamber, suspended in a timeless void."),
    L(NONE, "At its centre, a holographic interface projected ancient symbols and cryptic riddles, left by a long-lost civilization to test those who seek the Labyrinth's secrets."),
};
static const line_t o8[] = {
    L(NONE, "They had faced the trials of an ancient and mysterious place, and emerged stronger, wiser, and more connected."),
    L(NONE, "They were explorers, adventurers, and seekers of truth, and they knew that their journey had only just begun."),
};
static const line_t i9[] = {
    L(LEO, "Are we ready for this, Sparky? This is unknown territory."),
    L(SPARKY, "That's what makes it exciting, Leo. We're explorers. The unknown is our calling."),
    L(NONE, "They entered the wormhole, and reality twisted around them: a mixture of falling and flying, of being pulled apart and put back together."),
};
static const line_t o9[] = {
    L(NONE, "They learned to navigate the shifting gravity, to communicate with the luminous beings, and to understand the living energy that permeated everything."),
    L(NONE, "As they prepared to leave, they looked back at the shimmering wormhole: a gateway to endless possibilities."),
    L(NONE, "The adventure continued. The unknown awaited, and Sparky, Leo, and Fluffernutter were ready for whatever came next..."),
};
static const line_t i10[] = {
    L(NONE, "As they navigated their way back through the ethereal dimension, Sparky's eyes were drawn to a pulsating light on the horizon: a giant laser, oscillating through the spectrum of colours and emitting an alluring hum."),
    L(LEO, "Sparky, are you sure about this? Something feels off."),
    L(SPARKY, "I need to understand it, Leo. It's like nothing I've ever seen before."),
    L(NONE, "As they approached, alarms began to blare. An energy field surrounded the laser. A trap! Sparky tried to reverse course, but it was too late: a force field snapped into place around the ship."),
    L(NONE, "They were transported to a hidden space station, taken captive by a race of mechanical beings, and locked in a high-tech prison cell."),
    L(LEO, "We'll find a way out of this, Sparky. We always do."),
};
static const line_t o10[] = {
    L(NONE, "With teamwork, ingenuity, and a belief in themselves, they defeated the professor, disabled the laser trap, and made their escape."),
    L(NONE, "As they left the space station behind, Sparky looked back, his heart heavy with the weight of betrayal and the loss of his mentor."),
    L(SPARKY, "He taught me to be curious, Leo. I suppose I learned the rest from you."),
    L(LEO, "The rest?"),
    L(SPARKY, "What to be curious for."),
    L(NONE, "They were explorers, adventurers, and seekers of truth, united by a bond that could not be broken, and driven by a passion for discovery that knew no bounds."),
};


// ================================================================ part two: the singularity
// (the N64's own: the book ended at chapter 10)

static const line_t i11[] = {
    L(NONE, "Free of the laser trap, the ship limped through space. The giant laser had fried the atom crunch drive 6000, and every warning light on the console was blinking at once."),
    L(SPARKY, "We need a quantum drive core, Leo. A real one. And there's only one place to get one without selling the ship."),
    L(LEO, "Please say it's a soup kitchen."),
    L(SPARKY, "It's planet Purrsia. Their Grand Prix gives a quantum core to the winner. All we have to do is win a go-kart race."),
    L(LEO, "We? I've never driven anything faster than a shopping trolley."),
    L(SPARKY, "You won't be driving. You'll be in the sidecar. With the soup cans."),
};
static const line_t o11[] = {
    L(NONE, "Sparky crossed the line first, ears flat against the wind, with Leo whooping in the sidecar and a hundred thousand cats on their feet."),
    L(RACER, "Nobody's ever beaten me on my own track. Who ARE you?"),
    L(SPARKY, "A rocket scientist. It's mostly physics, really."),
    L(NONE, "With the quantum core installed, the ship purred back to life... and the radio crackled with a voice they had never heard before."),
};
static const line_t i12[] = {
    L(COMMANDER, "This is Commander Nova of the Intergalactic Emergency Service. To any ship in range: Colony Seven on asteroid Kibble is under a meteor storm. We need evacuation help. Now."),
    L(LEO, "That's us! We're any ship in range!"),
    L(SPARKY, "Meteor storms don't just happen, Leo. Something is pulling those rocks out of their orbits."),
    L(COMMANDER, "Eight colonists are still out among the domes. Get each of them to a rescue beacon, then get yourselves to the shuttle pad. You have ten minutes."),
};
static const line_t o12[] = {
    L(NONE, "The last colonist beamed aboard as the dome above them cracked like an eggshell. The shuttle lifted off through a sky full of falling stars."),
    L(COMMANDER, "You saved all of them. The Service owes you one, strangers."),
    L(SPARKY, "Commander, those meteors were falling toward something. What's out there?"),
    L(COMMANDER, "We don't know. Our sensors can't see it. Whatever it is, it bends light. You'd need a graviton lens, and the only one left is on the junk moon of Scrapheap."),
};
static const line_t i13[] = {
    L(NONE, "Scrapheap was a moon made of everything the galaxy had ever thrown away: rusted ships, broken robots, and a stadium built from a billion bottle caps."),
    L(CRUSHER, "WELCOME. TO. THE. CRUSHDOME. THE GRAVITON LENS BELONGS TO THE CHAMPION. I AM THE CHAMPION."),
    L(LEO, "Sparky, he's the size of a building."),
    L(SPARKY, "Then we need something bigger than a go-kart."),
    L(NONE, "Twenty minutes and a great deal of welding later, Sparky rolled into the arena in a monster truck built from junkyard parts, with Leo standing in the back holding a can of soup like a trophy."),
};
static const line_t o13[] = {
    L(CRUSHER, "SYSTEM... FAILURE. YOU ARE... THE CHAMPION."),
    L(LEO, "We're the champions! Sparky, we're CHAMPIONS!"),
    L(SPARKY, "And the lens is ours. Let's see what's hiding out there."),
    L(NONE, "Through the graviton lens, the empty patch of sky wasn't empty at all. At the heart of the galaxy a black wound was opening, and it was getting bigger."),
};
static const line_t i14[] = {
    L(SPARKY, "A singularity, Leo. A tear in space, swallowing stars. If it keeps growing, it will swallow everything."),
    L(LEO, "Everything? Like... soup?"),
    L(SPARKY, "Especially soup. To get close enough to study it we need a ship that can take the gravity, and the only hull strong enough belongs to a certain pirate."),
    L(CAPTAIN, "Arrr-ROOO! Sparky! Ye've come to me own port? Me cannons will be glad to see ye!"),
    L(SPARKY, "Leo, find the harbour's arms locker. I have a feeling we're going to need a bazooka."),
};
static const line_t o14[] = {
    L(NONE, "The flagship's engines coughed, sputtered and died. Captain Crotch Sniffer stood on his deck shaking a furious paw as Sparky and Leo made off in his spare starfighter."),
    L(CAPTAIN, "That's me best rocket! I'll get ye for this! ...Bring it back with a full tank!"),
    L(LEO, "Is it stealing if he's a pirate?"),
    L(SPARKY, "It's borrowing. For the good of the galaxy. We'll give it back... probably."),
};
static const line_t i15[] = {
    L(SPARKY, "The only way to the singularity is straight through the Tuna Nebula's asteroid belt. Fly through the beacon rings: each one recharges our boost and keeps the scanner locked on."),
    L(LEO, "Sparky, I need to tell you something. I get space-sick."),
    L(SPARKY, "We're in space ALL THE TIME, Leo."),
    L(LEO, "And I'm sick all the time. I just don't complain."),
};
static const line_t o15[] = {
    L(NONE, "They burst out of the asteroid belt into a silence so deep it felt like a held breath. Ahead, the singularity hung in space: a perfect black circle with a ring of fire wrapped around it."),
    L(SPARKY, "It's beautiful. And it's eating the galaxy."),
    L(LEO, "Can we... not get any closer?"),
    L(SPARKY, "We have to. The scanner says there's something on the debris at its edge. Something old."),
};
static const line_t i16[] = {
    L(NONE, "At the event horizon, the wreckage of a thousand swallowed ships drifted in a slow spiral. Time moved strangely here: Leo's watch ran backwards, then sideways."),
    L(SPARKY, "Stabilizer cores, Leo. Ancient ones. Whoever built these ships tried to stop a singularity once before. We need five of them."),
    L(LEO, "Did it work for them?"),
    L(SPARKY, "...Let's not dwell on that. And stay away from the edge. Falling in would be bad."),
};
static const line_t o16[] = {
    L(NONE, "Five ancient cores, glowing like captured stars, sat humming in the back of the rocket."),
    L(SPARKY, "I've seen this design only once before. In Professor Whiskertron's notebooks."),
    L(LEO, "Your teacher? The one with the laser trap?"),
    L(SPARKY, "He's the one person in the galaxy who could build a stabilizer from these. And to find him, we'll need a racing licence."),
};
static const line_t i17[] = {
    L(SPARKY, "Whiskertron's station moves. Only the racing guild of Comet Halley-Meow keeps track of it, and they only talk to champions."),
    L(RACER, "You again! The cat who beat me on Purrsia! This time it's the guild's own track, and the ice is MEAN."),
    L(MEATBALL, "Heh. Remember me, Sparky? The cage was a long time ago. But a race... a race is fair."),
    L(LEO, "Is that Meatball? From the cage? In a go-kart?"),
    L(SPARKY, "Everyone's a racer these days. Mind the ice, Leo. And keep the soup cans handy."),
};
static const line_t o17[] = {
    L(MEATBALL, "Good race, Sparky. Better than the cage. Nobody gets hurt, and there's a trophy."),
    L(RACER, "The guild's coordinates, champion. The Professor's station is out past Nebula Nine... and Nebula Nine is in trouble."),
    L(NONE, "As they took off, every emergency channel in the galaxy began to howl at once."),
};
static const line_t i18[] = {
    L(COMMANDER, "All ships, all ships! The singularity's pull has reached Nebula Nine. The planet is breaking up, and there are citizens stranded all over the city!"),
    L(SPARKY, "Commander, it's us again. We're landing. With the truck."),
    L(COMMANDER, "The evacuation rocket leaves in seven minutes. Bring everyone you can find. Three at a time in the back of that thing, I suppose."),
    L(LEO, "I'll keep them calm. I'm very calming. People say I'm like a warm bath."),
};
static const line_t o18[] = {
    L(NONE, "The evacuation rocket roared into the sky with every last citizen of Nebula Nine aboard, and the planet's broken crust tumbled slowly away toward the singularity."),
    L(COMMANDER, "That's twice you've saved my people. Whatever you need, the Service is with you."),
    L(SPARKY, "What we need is to reach Professor Whiskertron's station. But the Dog Star Armada is blockading it."),
    L(LEO, "Let me guess. Pirates."),
    L(SPARKY, "Every pirate in the galaxy, fleeing the singularity and robbing everything on the way."),
};
static const line_t i19[] = {
    L(CAPTAIN, "Arrr-ROOO! There's me starfighter! And the thieving cat inside it!"),
    L(SPARKY, "Captain, the singularity is going to swallow your whole fleet. Let us through!"),
    L(CAPTAIN, "The end of the galaxy is a pirate's best payday! Fighters, launch! Take back me rocket!"),
    L(LEO, "I'm on the guns! I'm on the guns! Which one's the trigger again?"),
};
static const line_t o19[] = {
    L(NONE, "The flagship's guns fell silent one by one, and the Armada scattered into the dark, howling."),
    L(CAPTAIN, "Ye win this round, cat. But the Crotch Sniffer never forgets! ...Also, could ye give me rocket back at some point?"),
    L(NONE, "Beyond the broken blockade, a familiar space station turned slowly in the starlight. Its lights were flickering. Its airlocks hung open. Something was very wrong."),
};
static const line_t i20[] = {
    L(PROFESSOR, "Sparky? Is that you? Thank the stars. My guard robots... the singularity has scrambled their circuits. They've locked me in my own laboratory."),
    L(SPARKY, "Professor. We need a singularity stabilizer. You're the only one who can build it."),
    L(PROFESSOR, "I know. I've seen it coming for months. That is why I wanted the secrets of the other dimension: to stop it. I went about it badly. I'm sorry."),
    L(LEO, "Apology accepted. Now where do you keep the bazookas?"),
    L(PROFESSOR, "The armoury, along the east corridor. And the stabilizer's parts are scattered through the station. Six of them. Bring them to me."),
};
static const line_t o20[] = {
    L(NONE, "The last rogue robot sparked and toppled. In the quiet, the Professor fitted the final part, and the stabilizer hummed to life in his paws."),
    L(PROFESSOR, "It needs charging. More energy than this station could ever make. It needs... a particle accelerator."),
    L(SPARKY, "Or a race track. Round a neutron star. At full speed."),
    L(PROFESSOR, "...The Singularity Speedway. You always were a strange student, Sparky. Strange, and brilliant."),
};
static const line_t i21[] = {
    L(PROFESSOR, "The stabilizer is mounted on your kart. Every lap round the neutron star charges it. Four laps at racing speed should do it."),
    L(RACER, "Champion! The guild heard you were racing the Speedway. Nobody's raced it in a hundred years!"),
    L(CAPTAIN, "Arrr-ROOO! A race for the fate of the galaxy? Then the Crotch Sniffer's in it! And I don't race fair!"),
    L(LEO, "Of course he's here."),
    L(SPARKY, "It's a floating track, Leo. No grass to run onto. If we fall off, we fall a long way."),
};
static const line_t o21[] = {
    L(NONE, "The stabilizer blazed like a new sun as Sparky crossed the line, fully charged."),
    L(CAPTAIN, "Beaten again?! By a cat and a man with SOUP?! That's it! No more mister nice pirate!"),
    L(LEO, "He was being nice before?"),
    L(NONE, "The ground shook. From the pit lane rose something enormous, made of steel and fury and stolen engine parts, with a dog's face on the front."),
};
static const line_t i22[] = {
    L(CAPTAIN, "Behold the MEGA SNIFFER! Forty tons of pirate steel! I'll take that stabilizer and sell it to the highest bidder!"),
    L(SPARKY, "There won't be any bidders if the galaxy is gone, Captain!"),
    L(CAPTAIN, "Then I'll sell it FAST!"),
    L(SPARKY, "Leo... remember the monster truck?"),
    L(LEO, "I never forgot it. I dream about it."),
};
static const line_t o22[] = {
    L(NONE, "The Mega Sniffer staggered, wobbled, and sat down with a crash that shook the neutron star. Its hatch popped open and a very dizzy pirate tumbled out."),
    L(CAPTAIN, "All right... all right. Ye win. Go. Save the galaxy. I like the galaxy. It's where all me stuff is."),
    L(SPARKY, "Thank you, Captain. You can have your rocket back... after we fly it into a black hole."),
    L(CAPTAIN, "...WHAT?"),
};
static const line_t i23[] = {
    L(PROFESSOR, "The stabilizer must reach the singularity's heart. The gravity will be immense. Follow the beacon rings down: they mark the only stable path."),
    L(SPARKY, "Leo, you don't have to come. This might be a one-way trip."),
    L(LEO, "Sparky, I've been average my whole life. If I'm going to do one extraordinary thing, I want it to be this. With you."),
    L(FLUFF, "*a very determined chirp*"),
    L(SPARKY, "...All right. All three of us. Hold on to something."),
};
static const line_t o23[] = {
    L(NONE, "Past the last ring the stars went out. The rocket slowed as if it were flying through honey, and then stopped altogether in a vast, silent dark."),
    L(LEO, "Sparky? Where are we?"),
    L(SPARKY, "Inside it. Where time stops."),
    L(NULL, "...visitors. how long it has been since anything came here that could still think."),
};
static const line_t i24[] = {
    L(NULL, "i am the null. i was here before the first star. i will be here after the last. everything you love falls into me in the end."),
    L(SPARKY, "You've been eating the galaxy."),
    L(NULL, "i am hungry. i have always been hungry. you would be hungry too, alone in the dark for so long."),
    L(LEO, "That's... actually really sad. Has anyone ever made you soup?"),
    L(NULL, "...what is soup."),
    L(SPARKY, "Leo, the bazooka. Those orbs are its shield. Knock them out, and we can get close enough to plant the stabilizer."),
};
static const line_t o24[] = {
    L(NONE, "The stabilizer flared, and the singularity's terrible hunger turned inside out. The darkness folded in on itself and bloomed into light: a brand new star, burning where the hole had been."),
    L(NULL, "...warm. it is warm. i did not know i could be warm."),
    L(NONE, "The swallowed stars came drifting back one by one, like lanterns on a river, and Nebula Nine settled into a gentle orbit round its new sun."),
    L(COMMANDER, "All ships, all ships. The emergency is over. Repeat: the emergency is over. Whoever you are out there... thank you."),
    L(NONE, "That night, on the ship, Leo made soup. A big pot. For everyone: Sparky, Fluffernutter, the Professor, Commander Nova, Turbo Tabby, Meatball... and, after some grumbling, Captain Crotch Sniffer."),
    L(SPARKY, "Leo, you know you're not average, don't you? You never were."),
    L(LEO, "I know, Sparky. I'm extraordinarily average. It's my superpower."),
    L(NONE, "And far out in the galaxy, a new star shone a little warmer, as if somebody had finally been given a bowl of soup."),
};

static const story_chapter_t chapters[NUM_CHAPTERS] = {
    { "SPACE CATS UNITE", "THE CRANBERRY PLASMA SYSTEM", i1, o1, N(i1), N(o1) },
    { "REVELATIONS AND REFLECTIONS", "CHINATOWN, SAN FRANCISCO - YEARS AGO", i2, o2, N(i2), N(o2) },
    { "PIRATES!", "DEEP SPACE", i3, o3, N(i3), N(o3) },
    { "CRISIS AND REPAIR", "ABOARD SPARKY'S SHIP", i4, o4, N(i4), N(o4) },
    { "FLUFFER-NUTTER", "A LUSH GREEN PLANET IN UNCHARTED SPACE", i5, o5, N(i5), N(o5) },
    { "FLUFFERNUTTER'S REVENGE", "ABOARD SPARKY'S SHIP", i6, o6, N(i6), N(o6) },
    { "THE LABYRINTH OF TIME", "THE FORBIDDEN REGION", i7, o7, N(i7), N(o7) },
    { "RIDDLES OF THE ANCIENTS", "THE HEART OF THE LABYRINTH", i8, o8, N(i8), N(o8) },
    { "ANOTHER DIMENSION", "BEYOND THE WORMHOLE", i9, o9, N(i9), N(o9) },
    { "THE LASER TRAP", "A HIDDEN SPACE STATION", i10, o10, N(i10), N(o10) },
    { "THE PURRSIA GRAND PRIX", "PLANET PURRSIA", i11, o11, N(i11), N(o11) },
    { "DISTRESS CALL", "COLONY SEVEN, ASTEROID KIBBLE", i12, o12, N(i12), N(o12) },
    { "MONSTER TRUCK MAYHEM", "THE JUNK MOON OF SCRAPHEAP", i13, o13, N(i13), N(o13) },
    { "BAZOOKA BAY", "THE PIRATE PORT OF BILGEWATER", i14, o14, N(i14), N(o14) },
    { "ROCKET RUN", "THE TUNA NEBULA ASTEROID BELT", i15, o15, N(i15), N(o15) },
    { "EVENT HORIZON", "THE EDGE OF THE SINGULARITY", i16, o16, N(i16), N(o16) },
    { "THE COMET CUP", "COMET HALLEY-MEOW", i17, o17, N(i17), N(o17) },
    { "EMERGENCY ON NEBULA NINE", "THE PLANET NEBULA NINE", i18, o18, N(i18), N(o18) },
    { "THE DOG STAR ARMADA", "THE DOG STAR BLOCKADE", i19, o19, N(i19), N(o19) },
    { "THE PROFESSOR'S REDEMPTION", "PROFESSOR WHISKERTRON'S STATION", i20, o20, N(i20), N(o20) },
    { "SINGULARITY SPEEDWAY", "THE NEUTRON STAR RING", i21, o21, N(i21), N(o21) },
    { "MONSTER MASH", "THE SPEEDWAY'S INFIELD", i22, o22, N(i22), N(o22) },
    { "INTO THE SINGULARITY", "THE GRAVITY WELL", i23, o23, N(i23), N(o23) },
    { "THE HEART OF EVERYTHING", "THE CENTRE OF THE SINGULARITY", i24, o24, N(i24), N(o24) },
};

const story_chapter_t *story_get(int chapter) { return &chapters[clampi(chapter, 1, NUM_CHAPTERS) - 1]; }

const char *who_name(who_t w)
{
    switch (w) {
    case WHO_SPARKY: return "SPARKY";
    case WHO_LEO: return "LEO";
    case WHO_ELDER: return "HAT ELDER";
    case WHO_LOCAL: return "LOCAL";
    case WHO_CAPTAIN: return "CAPT. CROTCH SNIFFER";
    case WHO_MEATBALL: return "MEATBALL";
    case WHO_CROWD: return "ANNOUNCER";
    case WHO_FLUFF: return "FLUFFERNUTTER";
    case WHO_CHIEF: return "VILLAGER";
    case WHO_SCIENTIST: return "LOST SCIENTIST";
    case WHO_PRINCESS: return "WARRIOR PRINCESS";
    case WHO_GUARDIAN: return "THE GUARDIAN";
    case WHO_ENTITY: return "ANCIENT ENTITY";
    case WHO_ECHO: return "AN ECHO";
    case WHO_BEING: return "LUMINOUS BEING";
    case WHO_PROFESSOR: return "PROF. WHISKERTRON";
    case WHO_ROBOT: return "GUARD UNIT";
    case WHO_COMMANDER: return "CMDR. NOVA";
    case WHO_COLONIST: return "COLONIST";
    case WHO_RACER: return "TURBO TABBY";
    case WHO_CRUSHER: return "THE CRUSHER";
    case WHO_NULL: return "THE NULL";
    default: return "";
    }
}

col3 who_color(who_t w)
{
    switch (w) {
    case WHO_SPARKY: return C3(0.35f, 0.9f, 1);
    case WHO_LEO: case WHO_GUARDIAN: return C3(1, 0.82f, 0.3f);
    case WHO_ELDER: case WHO_LOCAL: return C3(1, 0.45f, 0.65f);
    case WHO_CAPTAIN: return C3(0.95f, 0.2f, 0.15f);
    case WHO_MEATBALL: return C3(0.9f, 0.6f, 0.4f);
    case WHO_CROWD: return C3(0.45f, 1, 0.45f);
    case WHO_FLUFF: return C3(1, 0.75f, 0.45f);
    case WHO_CHIEF: return C3(0.5f, 0.95f, 0.45f);
    case WHO_SCIENTIST: case WHO_ECHO: return C3(0.6f, 1, 1);
    case WHO_PRINCESS: return C3(1, 0.6f, 0.9f);
    case WHO_ENTITY: case WHO_BEING: return C3(0.9f, 0.85f, 1);
    case WHO_PROFESSOR: return C3(0.85f, 0.55f, 1);
    case WHO_ROBOT: return C3(0.7f, 0.75f, 0.85f);
    case WHO_COMMANDER: return C3(0.4f, 1, 0.85f);
    case WHO_COLONIST: return C3(0.85f, 0.9f, 1);
    case WHO_RACER: return C3(1, 0.6f, 0.25f);
    case WHO_CRUSHER: return C3(0.95f, 0.55f, 0.35f);
    case WHO_NULL: return C3(0.75f, 0.6f, 0.95f);
    default: return C3(0.65f, 0.62f, 0.7f);
    }
}

const char *pickup_name(pickup_kind p)
{
    static const char *const names[PK_COUNT] = {
        "CATNIP", "STYROFOAM", "PEANUT BUTTER", "CAT FOOD", "TANG", "CANNED SOUP", "ATOM CRUNCH PART", "WELDER", "FISH",
        "MOONBERRY", "TIME SHARD", "ANCIENT KEY", "MOTE OF LIGHT", "ENERGY SPRITE", "ACCESS CARD",
        "BAZOOKA", "ROCKETS", "STABILIZER CORE", "STABILIZER PART", "OXYGEN",
    };
    return names[p];
}
