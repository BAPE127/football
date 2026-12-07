# Performance budget (PSP 333 MHz CPU, 32 MB user RAM, 2 MB VRAM)
| Item | Budget |
|---|---|
| Frame | 33.3 ms (30 fps); sim ≤ 8 ms, draw submit ≤ 6 ms |
| Triangles / frame | ≤ 12k (22 players × 300 = 6.6k, stadium ≤ 4k, UI rest) |
| VRAM | 2 MB: draw 2×(512×272×4)=1.06 MB + depth 16-bit 0.28 MB → remaining ~0.6 MB textures (use 4/8-bit CLUT, 16-bit) |
| RAM | engine ≤ 8 MB, DB ≤ 6 MB (FBS ~134 teams × 85 players), dynasty ≤ 6 MB |
| Load | menu→game ≤ 3 s |
