# The Lead's answer and restraint rules

These rules act only while the **Lead bank** is above Off. At Off the Lead plays exactly as in 0.4. The engine code
is in `firmware/src/dsp/amb.c` (`ld_pb_hold`, `ld_pb_drop`, `ld_pair_end`, and the form choice in `ld_pb_take`).
The tests are in `tests/test_bank.c` (`rules`, `keys_first`).

The Lead plays in pairs: a call, then its answer. These rules decide when an answer comes, when it doesn't, how
long the Lead may keep talking, and how fast it may get louder in shape.

1. **Answers wait for their window.** With the Conductor on, the answer to a bank call waits while another part has
   the foreground (the Sequence's or Sequence 2's turn), checking again every beat for up to two bars. If the window
   doesn't open, the call is left unanswered. In the Conductor's closing space it is left unanswered at once. The
   theme's answer is never dropped: after two bars it plays anyway.
2. **Some calls are left unanswered.** Each bank call has a chance to stand alone, set by its job: arrivals and
   withdrawals already close, so half of them stand alone; suspensions 40%, transitions 35%, openings 25%,
   statements and continuations 15%. The answer's time is kept as silence, at least the call's own length.
   Two calls running are never both left unanswered (the second's answer plays, after its window if it has to),
   and the theme, the keys' call and a sentence's phrases are always answered.
3. **No barrage.** The Lead never plays more than three exchanges in a row with under two bars' rest between them;
   the third's rest becomes two bars. (In the twenty scenes the Lead's own rests already keep this, even with
   Phrases all the way up, so this rule is a guard: in the tests it never had to lengthen a rest.)
4. **Restrained escalation.** A bank idea's form still follows intensity (restrained when calm, intense at the top
   of a rise), but each new bank idea goes at most one step above the last one (restrained, then the idea, then
   intense), and never intense twice running.
5. **The keys come first.** This was already the Lead's behaviour and stays so with the bank: a key cuts the Lead's
   own phrase at once, and the Lead's own phrases wait two bars after the key is let go. With the Conductor on, the
   player's Lead takes the foreground from the other parts.
6. **Harmony and register.** Also already in place: a bank answer is played in its call's octave, its held notes are
   fitted to the chord sounding, and a bank idea is placed in the octave nearest the Lead's register.

What these rules don't do yet: other parts answering the Lead, and the Lead answering them. That is the next item,
with the bass, accompaniment and drum banks.
