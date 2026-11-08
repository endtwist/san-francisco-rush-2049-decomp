# Extracted Assets (PNG reference)

All files are decoded straight from the game ROM's data in RDRAM dumps
(the shipped Rush2049-Mac app uses the same pixel data as raw .rgba).

- `track1_textures/` — Track 1 (San Francisco): 296 textures
- `track4_textures/` — Track 4: 272 textures
- `car_rocketzx/` — ROCKET ZX: 19 body strips (16×N CI4, red-ramp
  palette TLUT 0x80384C60 group 2) + wheel + shadow + coin
- `renders/` — app render verification screenshots

Naming: `tex_<RAM address of the texture's DL>.png` — the address is the
key the mesh JSON uses to bind the texture to triangles.
