# Canoe changes

Plain-English notes on what Canoe changes compared with stock Felucca. Newest first.

## Unreleased

- **HOME is your band.** Press HOME to see all four tracks at once: DRUMS, BASS, CHORDS and TUNE, each with
  its own color and picture. The big one is the one the keys play. Turn SELECT to pick another. A track
  that is turned off says QUIET.
- **Four knobs with plain names.** On the band screen KNOB 1 to 4 are BRIGHT, WOBBLE, ECHO and LOUD, for
  every sound.
- **Hold HOME for six picture buttons.** SAVE, MY SONGS, START OVER, SPEED, NOTES and LOUDNESS. Turn
  SELECT to pick one, press OCT+ to open it, press HOME to go back. START OVER asks first, and saved songs
  stay.
- **Speed is on the SPEED button now.** SELECT picks a track on the band screen, so change the speed with
  hold HOME, then SPEED, or by holding GLO and turning SELECT. On the other pages SELECT is still the speed.
- **For grown-ups:** Felucca's own menu is still there. Hold HOME, and on the picture buttons hold HOME again.
- **Turn it on and make a beat.** The FM-1 now starts on the drum grid. The 16 white keys are
  the 16 steps, the black keys pick the drum, and the screen shows every drum. Press PLAY to
  hear it.
- **SEQ always takes you back to the drums.** From any page, press SEQ to get the drum grid.
  Press SEQ again for the other step pages, as before. To write notes for another track, turn
  ALGORITHM while you are on the step page.
- **Plainer drum names.** The hi-hats are called HAT and OPEN instead of HATCL and HATOP.

(Code: `firmware/src/kids.c`, `firmware/src/kids_draw.c` and a few small hooks; the pictures come from
`tools/gen_kids_art.py`. Build with `CANOE_KIDS=0` for stock Felucca.)
