# Build
```bash
scripts/setup_toolchain.sh   # once
export PSPDEV=/opt/pspdev PATH=$PSPDEV/bin:$PATH
mkdir -p build && cd build && psp-cmake .. && make && cd ..
scripts/make_iso.sh          # -> CollegeFootballDynasty.iso
scripts/test_boot.sh         # boots ISO in PPSSPPHeadless, saves screenshot
```
# Install on TrimUI Smart Pro S
Copy `CollegeFootballDynasty.iso` to the folder where your existing PSP games live on the SD card (commonly a `PSP`/`Roms/PSP` folder; this differs by firmware — look where other PSP ISOs are). Launch it from the PSP/PPSSPP entry. Saves are written to PPSSPP's memstick `PSP/SAVEDATA` (not yet implemented).
