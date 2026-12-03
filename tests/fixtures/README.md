# Test fixtures

These clips are inputs for the tests in `tests/core/FrameExtractorTest.cpp`.
The tests hash the extracted pixels and compare them against stored values, so
the files must stay byte-for-byte unchanged. `.gitattributes` marks this folder
as binary to stop git from altering them.

| File | Codec | Size | Pixel format | Frames | Covers |
|---|---|---|---|---|---|
| `fixture-8bit.mp4` | H.264 High | 320x240 | `yuv420p` | 25 at 25 fps (1 s) | 8-bit conversion, BT.601 default, frame timing |
| `fixture-10bit.mp4` | H.264 High 10 | 320x240 | `yuv420p10le` | 25 at 25 fps (1 s) | 10-bit to 8-bit conversion, BT.601 default |
| `fixture-sar.mp4` | H.264 High | 320x240, SAR 2:1 | `yuv420p` | 25 at 25 fps (1 s) | Non-square pixels: displays at 640x240 |
| `fixture-sar-unknown.mp4` | H.264 High | 360x240, no SAR | `yuv420p` | 25 at 25 fps (1 s) | Unknown SAR treated as square pixels |
| `fixture-sar-odd.mp4` | H.264 High | 322x240, SAR 3:2 | `yuv420p` | 25 at 25 fps (1 s) | Odd display width rounded down to even: displays at 482x240 |
| `fixture-rotated.mp4` | H.264 High | 320x240, rotated 90° counterclockwise | `yuv420p` | 25 at 25 fps (1 s) | Display rotation: displays at 240x320 |
| `fixture-rotated-upright.mp4` | H.264 High | 240x320, rotated 90° counterclockwise | `yuv420p` | 25 at 25 fps (1 s) | Display rotation on sideways frames, like phone video: displays upright at 320x240 |

All clips leave color space and range unsignaled, so the tests also exercise
the defaults from F6. All of them are under 720 lines, so that means BT.601,
limited range.

Frames are 0.04 s apart, so there is no frame at exactly 0.5 s. A request for
0.5 s must return the frame at 0.48 s (the greatest timestamp at or before the
requested time), not the one at 0.52 s. `Fixture8BitTimestamps` checks this.

## How they were made

The 8-bit and 10-bit clips use FFmpeg's `testsrc2` pattern, which has sharp color edges and
gradients. That is where different conversion code paths are most likely to
disagree. The 320x240 size is large enough for swscale to use the same SIMD
paths it uses on real video.

```sh
ffmpeg -f lavfi -i testsrc2=size=320x240:rate=25:duration=1 \
  -c:v libx264 -pix_fmt yuv420p -bitexact fixture-8bit.mp4

ffmpeg -f lavfi -i testsrc2=size=320x240:rate=25:duration=1 \
  -c:v libx264 -pix_fmt yuv420p10le -bitexact fixture-10bit.mp4
```

The encoder was x264 core 165 at its default settings (CRF 23). `-bitexact`
keeps version strings out of the files.

`fixture-sar.mp4` stores non-square pixels. The pattern is drawn at 640x240,
squeezed to 320x240, and tagged with a sample aspect ratio (SAR) of 2:1, so
each pixel is shown twice as wide as it is tall. A player stretches it back to
640x240. Without the SAR applied, the image looks squeezed.

```sh
ffmpeg -f lavfi -i testsrc2=size=640x240:rate=25:duration=1 \
  -vf "scale=320:240,setsar=2/1" \
  -c:v libx264 -pix_fmt yuv420p -bitexact fixture-sar.mp4
```

The SAR is stored in both the MP4 container and the H.264 bitstream.

`fixture-sar-unknown.mp4` does not signal a SAR, so it is treated as square
pixels (1:1). No other fixture is 360 pixels wide, so the test proves the
width passes through unchanged.

```sh
ffmpeg -f lavfi -i testsrc2=size=320x240:rate=25:duration=1 \
  -vf "scale=360:240,setsar=0/1" \
  -c:v libx264 -pix_fmt yuv420p -bitexact fixture-sar-unknown.mp4
```

`fixture-sar-odd.mp4` checks the rounding. With a SAR of 3:2, its 322-pixel
width scales to 483, an odd number. ffplay rounds the display width down to an
even number, so the expected width is 482.

```sh
ffmpeg -f lavfi -i testsrc2=size=322x240:rate=25:duration=1 \
  -vf setsar=3/2 -c:v libx264 -pix_fmt yuv420p -bitexact fixture-sar-odd.mp4
```

A SAR such as 321:320 does not work here. When encoded, the file is tagged 1:1.

`fixture-rotated.mp4` is a copy of `fixture-8bit.mp4` with a display matrix
added. It is not re-encoded, so its stored frames are identical to the 8-bit
clip's. Only the metadata tells a player to rotate it.

```sh
ffmpeg -display_rotation 90 -i fixture-8bit.mp4 -c copy -bitexact fixture-rotated.mp4
```

`-display_rotation` is an input option, so it goes before `-i`. The angle is
counterclockwise, so 90 here is 270 clockwise, the `Rotation::clockwise270` case.
ffprobe reports it as `rotation=90`. A player turns the 320x240 frame on its
side, so it displays at 240x320.

To compare the stored frames with `fixture-8bit.mp4`, pass `-noautorotate`.
Without it, ffmpeg rotates the frames while decoding them.

The rotated frame is on its side because the stored frames were already
upright. A display matrix doesn't say "put this upright". It says "rotate the
stored frame by this much", and a player has no way to know which way up the
content is.

`fixture-rotated-upright.mp4` is stored the way a phone records portrait video:
the frames are sideways, and the rotation turns them upright. The pattern is
drawn at 320x240, turned 90° clockwise to 240x320, and encoded. The same 90°
counterclockwise rotation as `fixture-rotated.mp4` is then added, so a player
shows it upright at 320x240.

```sh
ffmpeg -f lavfi -i testsrc2=size=320x240:rate=25:duration=1 \
  -vf transpose=clock -c:v libx264 -pix_fmt yuv420p -bitexact stored.mp4

ffmpeg -display_rotation 90 -i stored.mp4 -c copy -bitexact fixture-rotated-upright.mp4
```

`stored.mp4` is an intermediate file and is not committed. Because the frames
are re-encoded after the turn, they don't match `fixture-8bit.mp4` byte for
byte, so a test can't compare the two directly the way it can for
`fixture-rotated.mp4`.

## Changing a fixture

Please do not re-encode these files to "refresh" them. A different FFmpeg or x264
version can produce different bytes from the same command, which changes the
decoded pixels and breaks the stored hashes.

If you need a new fixture, add a new file instead. Record the expected hash from
the test's failure message, then confirm that macOS and Linux give the same
value before committing it.
