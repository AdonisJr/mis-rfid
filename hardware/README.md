# Terminal case (3D print)

Landscape wall case for the ESP32-3248S035 touch display + RC522 reader. Source: `rfid_terminal_landscape.scad` (OpenSCAD). The STLs are exports of that file.

## Parts

| File | Print | Notes |
|---|---|---|
| `case_front.stl` | black PLA/PETG, face down, no supports | 126 x 174 x 38 mm |
| `case_back.stl` | black PLA/PETG, flat (wall side down, lip up) | 126 x 174 x 6 mm |
| `case_diffuser.stl` | white or translucent PLA/PETG, 3 light-line inserts | 63 x 69 x 3.2 mm |

All-black shell plus white diffusers. `SEPARATE_TRIMS = false`, so the side trims are part of the black shell (paint them silver if wanted).

## Before the real print

1. Print `PART = "test"` first (thin front slice, about 1 hour) to test-fit the board.
2. Values marked `MEASURE` in the `.scad` (mounting holes, glass, USB position, RC522 size) are estimates. Check them on the delivered board.
3. Re-export the STLs per `PART` with F6, then Export STL.

## Hardware

- 4 M3 self-tapping screws into the cover bosses (countersunk, `BOSS_POS`).
- 2 wall screws on the keyholes; the device slides down onto them.
- The display pads are solid: drill 2.5 mm pilots at the real hole positions, or use foam tape.
