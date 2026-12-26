# Core test build 2

Answers to the findings from the local test15 server. Class names and saved vehicles stay.

## Please look at

1. **CT97 on the CX10 HF**, secured: on foot beside the parked truck, then driving. The truck's driver now sees a copy fixed to the truck, as on the H800; nobody's computer moves the real machine any more.
2. **Chains** on every deck, with one machine and with several, and on vanilla cars. Release and secure again: they go and come within a second.
3. **Starting with loose loads**: H800, CX10 HF and every towing vehicle start and drive, and the driver is told what is loose. Ramps that are not folded still stop the truck, now with the reason. A secured machine still does not start.
4. **CX10 towing a loaded HD24**, with an empty deck and with a machine on the CX10 HF's own deck.
5. **Refuelling** every vehicle with petrol from a jerry can and a bottle. Caps are on the left side, the CT97's on its left rear post. Places and tank sizes: `FUEL.md`. The HF25 keeps its gas cylinder.
6. **CT97, setting down** pallets, crates and bins, empty and loaded, on open concrete. A transfer that a script error cut short used to block every later one with "The inventory refused the transfer. Try again."; now the next attempt carries on. That is the likely cause of the report, not a proven one. If it is still refused, send the script log: the `[DI freight]` line names the reason.
7. **Getting out** of the CT97 with each tool, arms down and raised, and just after letting go of the levers. DayZ's exit movement ended on top of the left track, where any movement of the machine counted as being run over. The driver now ends on the ground beside it. The other machines use the same rule.

If something still jerks, send the script log: `[DI8 cab]` lines name the towing vehicle and measure how evenly it moves itself, `[DI8 client]` lines how closely the trailer follows it.

## Known limits

- Chains are laid while carrier and machine stand still. Someone who first meets a loaded carrier under way sees them at its next stop.
- The HF25 on its marks alone on an H800 or a trailer, and the ZB170 on the SD48, keep the chains built into their models.
- An unsecured machine on a moving deck is held by friction only and can slide off.
