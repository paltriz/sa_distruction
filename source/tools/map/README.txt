Tools for testing SA Destruction on the REAL map of the game (v4.3)
===================================================================

These scripts read the game's own files and turn pieces of the map into scene files for
test/host_test.c (-city). The game files themselves are NOT part of this package: you need your
own copy of GTA San Andreas (PC, 1.0). Nothing is written to the game folder - the scripts only read.

What is read:
    models/gta3.img        the models (DFF), their collision (COL) and the placements of the
                           streamed objects (binary IPL)
    data/maps/**           the model lists (IDE) and placements (IPL), view-blocking boxes ("occl")
    data/object.dat        which objects the game keeps as movable things (lamp posts, fences ...):
                           these are not in the pool of buildings and the mod never sees them

Where the files are:  set SA_GAME to the folder of the game, or SA_IMG / SA_MAPS / SA_OBJECT_DAT
one by one. The first run builds an index (SA_CACHE, default samap_cache.pkl; about one second).

    export SA_GAME="/path/to/GTA San Andreas"

samap.py      the readers: IMG archive, IDE, IPL (text and binary), COL 1/2/3
mkscene.py    one scene: every object within R metres of a placed model, with visible mesh, collision
              (triangles, boxes, spheres), texture names, far-away stand-ins (LOD) and their links,
              the view-blocking boxes
                  python3 mkscene.py <model id> <radius> out.city [which placement]
mksession.py  a SADestruction.log written by the game -> the scene its explosions took place in and
              a script that fires them again in the same order (F5 and F8 included)
                  python3 mksession.py SADestruction.log out.city out.txt
              Played with   host_test out.city -city out.txt -v   the log of the test can be laid
              beside the log of the game. (The first session checked this way matched the game's log
              almost line for line - number of pieces, heap heights, the chain of collapses.)
scanall.py    every building of the map, one after the other: scene, test mode, shots at its walls;
              one line per model with what happened and what the place looks like afterwards
                  python3 scanall.py <host_test binary> out.tsv [part parts]
              (about 4300 models; an hour on two cores with   ... 0 2 &  ... 1 2 & )

Building the test program:   gcc -O2 -o host_test test/host_test.c -lm
Playing a scene:             host_test scene.city -city script.txt [-v] [-dump prefix]
The script commands are listed at the top of test/city.inc.c; the scenes that belong to the fixed
checks of this version are made by test/city/make_scenes.sh and run by test/run_city.sh.
(A script named like  hall8419-f10.txt  is a second script for the scene  hall8419.city .)

What the test looks at after the last command (the lines it prints):
    holes     seen from straight above: places where something was drawn before and NOTHING is now
    float     cells of 2 m of an object that hang in the air (nothing under them, touching nothing)
    stillup   places of a building that came down that still stand 10 m and more above its foot
    ghost     view-blocking boxes that are still there where the scene is 5 m and more lower now
    steep     triangles of rubble stretched over more than 6 m of height
    apron     triangles of rubble that hang straight down from the rim of a heap lying over a hole in the land
and then F8 is pressed: every mesh, every collision block, every object flag and every view-blocking
box must be exactly as at the start.

What the scenes cannot show: how the game draws (textures, lighting, what its renderer leaves out),
water, sound, timing, peds and vehicles.
