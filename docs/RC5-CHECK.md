# RC5: what to check in the game

RC4 failed with loads on the trailers. These are the same combinations, on the local server. Tow each one at normal road speed, swerve once, take one tight bend and brake hard.

| | Trailer behind | Load | RC4 | Look for |
| --- | --- | --- | --- | --- |
| 1 | SD48 behind the BR950 | ADA (`OffroadHatchback`) | failed | the car stays put on the deck, seen from the driver's seat |
| 2 | HD24 behind the H800 Flatdeck | ADA | failed | the same |
| 3 | HD24 | HF25 | failed | the forklift stays straight, the trailer does not swing out |
| 4 | HD24 | CT97 | failed | the trailer follows the truck |
| 5 | SD48 | HF25 | passed | still as good |
| 6 | SD48 | CT97 | passed | still as good, chains look right |
| 7 | HD24 | empty | passed | still as good |

Then, if you have time:

8. The ADA's colour, doors and wheels from the driver's seat while towing. Take a door off first: the copy must show that too.
9. Stop, release the load, drive it off. The real car must be back, with nothing missing.
10. Another vanilla car, for example `CivilianSedan` or `Hatchback_02`.
11. Two loads on the SD48: the CT97 at the back, the ADA in front.
12. Tow the HD24 with a load behind the CX10.
13. Restart the server with a load tied down on each trailer. Both must still be tied down.

A load tied down in RC4 keeps its old, slightly wrong tilt. Release and secure it once.

Tell me the number and what you saw. A short video from the driver's seat helps most.
