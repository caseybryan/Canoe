# Canoe changes

Plain-English notes on what Canoe changes compared with stock Felucca. Newest first.

## Unreleased

- **Hold HOME and SAVE together to start over.** They are next to each other. Keep holding while the bar fills, and the
  screen asks START OVER? Press OCT+ for yes or OCT- for no. Let go early and nothing happens. The START OVER picture
  under HOME asks the same question.
- **Get your old song back.** After starting over, press OCT- and the whole song comes back: notes, sounds and speed.
  You can still get it later: hold HOME and SAVE again and press PLAY. Your new song is kept in its place, so you can
  swap between the two. Starting over twice by accident does not lose your song.
- **For grown-ups:** the old song is only remembered while the FM-1 is on. Songs you saved are never touched.
- **Press REC to make a loop.** Pick a track, press REC, and the screen counts 4, 3, 2, 1. Then play. After one time
  round the recording turns itself off and your loop keeps playing. If the band is already playing, it plays on and
  the count comes just before the loop starts again. If you play nothing, it waits and goes round again.
- **GOT IT.** After a loop: press REC to add more on top, OCT- to take it back, or OCT+ to keep it. Turn SELECT to go
  to the next track. A long note you add never wipes out the notes that were there.
- **SHORT, MEDIUM or LONG.** Turn KNOB 1 to pick how long the loop is (1, 2 or 4 bars). Drums start SHORT, the others
  MEDIUM. Make a loop longer and it repeats what you played.
- **Start one loop again.** Hold REC down and the old loop on that track goes, ready for a new one. The other tracks
  stay.
- **For grown-ups:** hold SEQ and press REC for Felucca's step recording. The click and its loudness are in Felucca's
  menu.
- **HOME is your band.** Press HOME to see all four tracks at once: DRUMS, BASS, CHORDS and TUNE, each with
  its own color and picture. The big one is the one the keys play. Turn SELECT to pick another. A track
  that is turned off says QUIET.
- **Four knobs with plain names.** On the band screen KNOB 1 to 4 are BRIGHT, WOBBLE, ECHO and LOUD, for
  every sound.
- **Hold HOME for six picture buttons.** SAVE, MY SONGS, START OVER, SPEED, NOTES and LOUDNESS. Turn
  SELECT to pick one, press OCT+ to open it, press HOME to go back.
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

(Code: `firmware/src/kids.c`, `firmware/src/kids_draw.c`, `kids_loop.c`, `kids_seq.c`, `kids_over.c`, `kids_keep.c` and a few small hooks; the pictures come from
`tools/gen_kids_art.py`. Build with `CANOE_KIDS=0` for stock Felucca.)
