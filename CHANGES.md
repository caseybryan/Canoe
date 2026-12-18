# Canoe changes

Plain-English notes on what Canoe changes compared with stock Felucca. Newest first.

## Unreleased

- **Turn it on and make a beat.** The FM-1 now starts on the drum grid. The 16 white keys are
  the 16 steps, the black keys pick the drum, and the screen shows every drum. Press PLAY to
  hear it.
- **SEQ always takes you back to the drums.** From any page, press SEQ to get the drum grid.
  Press SEQ again for the other step pages, as before. To write notes for another track, turn
  ALGORITHM while you are on the step page.
- **Plainer drum names.** The hi-hats are called HAT and OPEN instead of HATCL and HATOP.

(Code: `firmware/src/kids.c` and a few small hooks. Build with `CANOE_KIDS=0` for stock Felucca.)
