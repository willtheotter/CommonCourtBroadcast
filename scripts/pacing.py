"""Broadcast pacing shared by the replays: how long a graphic stays on before something replaces it.

A card (or tower page) stays on air at least MIN_ON real seconds before another one takes its place; a swap asked
for sooner is skipped (the next event asks again), except the last one of a replay, which waits out the rest of
the time instead, so every replay still ends on the card it should.
"""
import time

MIN_ON = 6.5          # real seconds a card stays on before another replaces it (6 s at least, always)
LOWER_THIRD_SECONDS = 6.5   # 6 s at least, always
DEFAULT_SPEED = 4     # the demo's replay speed
SPEEDS = (1, 2, 3, 4, 5, 8, 10, 20)


class Dwell:
    def __init__(self, min_on=MIN_ON):
        self.min_on = min_on
        self.since = None

    def ready(self):
        return self.since is None or time.monotonic() - self.since >= self.min_on

    def swap_ok(self, last=False):
        """True when a swap may happen now; on the last event it waits until it may."""
        if self.ready():
            return True
        if last:
            time.sleep(max(0.0, self.min_on - (time.monotonic() - self.since)))
            return True
        return False

    def took(self):
        self.since = time.monotonic()
