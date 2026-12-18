# Canoe changes

Plain-English notes on what Canoe changes compared with stock Felucca. Newest first.

## Unreleased

- **Turn it on and make a beat.** The FM-1 now starts on the drum grid. The 16 white keys are
  the 16 steps, the black keys pick the drum (kick, snare, clap, hats, tom, rim, bell), and the
  screen shows every drum. Press PLAY to hear it. HOME and the other pages work as before, and
  SEQ brings you back to the drums while track 4 is picked.
  (Code: `firmware/src/kids.c`, switched off with `CANOE_KIDS=0`.)
