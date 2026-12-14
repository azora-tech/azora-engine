# Animation Core

[2D roadmap](../../ROADMAPs/0.1/2d/README.md) · [Movie Maker roadmap](../../ROADMAPs/0.1/movie-maker/README.md) · [Runtime API](src/core.az)

The Engine owns keyframe ordering, time in seconds, sampling, event selection and playback state. Studio owns timeline gestures, scrub controls and editing history. Games and previews use the same clock.

## Playback contract

- Insert keys and markers in any order. Equal times preserve insertion order. Use the span's `valid` flag before accessing an empty track. `sampleReal` returns zero for an empty track and holds the nearest pose outside the keyed interval.
- Transfer an owned clip with `playingPlayer(take clip)`. A timeline takes ownership of its players. `Timeline.at` returns a borrow into a nonempty timeline. Read it before the next mutation.
- Call `advance` before `playerEvent`. For forward elapsed time the window excludes the starting instant and includes the destination. The query returns the first marker crossed, including the return leg of a ping-pong cycle. Querying the same window twice returns the same result.
- Seeking closes the event window. A paused or finished player keeps its pose. The next inactive step produces no event. A one-shot clip can still deliver its final marker on the step that finishes it.
- `normalizeWeights` modifies the requested prefix in place, limited to available entries. Negative weights become zero. An all-zero blend stays zero.

## Verification

Run `bash tests/qualify-tilemap-animation.sh` from the Engine root. The [native runner](../../tests/qualify-tilemap-animation.sh) builds the project, checks the sources and runs the tests with the matching runtime.

- [x] [Core tests](src/core.az) cover easing, sorted scalar keys, loop modes, player state, marker delivery, timeline scaling and blending.
- [x] [Regression tests](src/playbacktests.az) cover empty and single-key tracks, generic keys, capacity growth, ties, multiple wraps, turns, pauses, silent seeks, zero duration, clamped playback and weight bounds.
- [x] [Integration](../../tests/tilemap-animation/src/main.az) samples a sprite at the wrapped player time after delivering a marker.
- [ ] Verify nested shot evaluation, reverse timeline scrubbing policies and offline frame export as part of Movie Maker.

The macOS arm64 run on 14 December 2026 passed all 18 Animation Core unit tests. See the [audit](../../ROADMAPs/0.1/AUDIT.md#test-record) for the other suites.
