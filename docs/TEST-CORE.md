# Core test build 1

The whole fleet on DayZ Industrial Core. Class names are those of test15; saved vehicles stay.

## New to try

1. **Two machines on the HD24**: CT97 at the back, an HF25 or a car in front. The SD48 takes three.
2. **Vanilla cars on any deck**: Ada, Gunter, Sarka, Olga, Humvee; the M3S truck fits the SD48. Drive on, get out, look at the car or the deck, *Secure*.
3. **Example addon** `EX_Trailer` (no scripts): lower its ramp at the back, drive a car up, secure, raise the ramp, back a vanilla M3S (`Truck_01_Covered`) up to the ring, *Couple trailer* at the ring, release the parking brake, drive.
4. **Example freight** `EX_MachineCrate`: HF25, ZB170 and CT97 forks pick it up, stack it and set it in bays, also in the two places at the front of `EX_Trailer`.
5. Leave everything loaded and coupled and let the server restart. Vanilla cars and trucks stay too while they are tied down or coupled. On their own, admin-spawned ones follow DayZ's economy, which removes them after 3 seconds without a player near.

## Known limits

- Core draws no chains on the example trailer. The machine is held all the same. (Drawn since build 2.)
- The SD48 still couples to the BR950 only.
- Freight is not checked against a machine that is wider than its zone; the lifter refuses if something is in the way.
- A trailer driver's view of a vanilla car or truck as cargo shows the real vehicle, which may trail the deck slightly at speed.
