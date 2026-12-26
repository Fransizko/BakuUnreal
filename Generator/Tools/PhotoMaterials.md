# Baku photographic textures

The Unity resources are ready to import. Sources and licences are recorded in
Assets/StreamingAssets/BakuPhotoCredits.txt. To regenerate from the ten JPEGs
in Tools/data/photos, run from the project root in PowerShell with Node.js:

```powershell
.\Tools\prepare-photos.ps1
node Tools/register-coast.js
node Tools/sky-align.js 329 382 .323 0
Copy-Item Tools/data/photos/sky.jpg Assets/Baku/Resources/Textures/bakuSkySat.jpg
node Tools/photo-materials.js
node --max-old-space-size=6144 Tools/build_city.js
node Tools/verify.mjs
node Tools/preview.js Logs/QalaFinal.png -149 14 -32 -191 21 16 52
node Tools/preview.js Logs/NizamiFinal.png 118 17 783 101 20 789 72
```

Additional street-level views can be regenerated with the same tool.

```powershell
node Tools/preview.js Logs/Puppet.png -58 10 155 -38 13 124 43
node Tools/preview.js Logs/Gov.png 1150 15 750 1113 30 861 54
node Tools/preview.js Logs/Hilton.png 952 23 710 856 46 684 55
node Tools/preview.js Logs/Museum.png 302 12 350 260 16 416 54
```

The theatre entrance uses a rectified front elevation. The roof, spires,
balustrade and steps are approximations. The government towers and Hilton
wings reuse photographed facade sections. The museum repeats a single window
bay. The asphalt sample repeats on Neftçilər prospekti where the mapped
surface is asphalt. No lane positions are inferred from the texture.

The previews use a software renderer without Unity lighting or terrain
shader effects. Logs/coast.png shows the registration samples. The satellite
layer supplies distant colour at roughly 10 metres per source pixel. Alignment
uses shoreline features, so individual parcel boundaries are approximate.
Logs/fit.png compares SkySat to mapped roads (red) and coastline (green).
The fit uses grey, low-contrast road samples. Ground.shader stores the fitted
coefficients multiplied by four for the original 3792 x 2133 image. The central
area uses about 0.77 m per pixel with a 64-pixel fade at the edges. Recheck
the overlay and update the shader constants when changing imagery or OSM.
Unity preserves the local grass and paving scans for near-field detail.

Maiden Tower uses two repeating patches. The wall and cobblestone patches
are shared by matching surfaces. Relation 5761344 uses a repeated photographed
window pair with an estimated 14.4 m facade height. The derived relief maps
are inferred from luminance. Slit positions, balcony spacing and mouldings are
estimates from oblique photographs. Old Town doorway and arch textures come
from road.jpg and are shared across different premises. Street signs favour
the building containing the mapped POI. Doorway and sign positions may differ
from actual entrances. The renderer batches geometry by material and district.

## Map names and road checks

Use F2 in play mode to open the local map. Type a name, use Enter to move
between matches, arrows to pan, mouse wheel to zoom and Esc or F2 to close.
Map labels are decluttered by zoom. Names use name:az or name. Unnamed parks
retain an empty name. Source IDs in mapNames.json are independent of mesh IDs.
Regenerate labels only with node Tools/map-names.js from the project root.

The road graph uses original OSM node IDs. Tools/verify.mjs checks each
exported traffic edge and checks for missing or extra directed segments
against adjacent source coordinates to 1 cm of local
projection rounding tolerance. That tolerance measures export consistency
only. Central Baku is a bounded extract and areas outside it are not included.
Road widths without surveyed values, grade separation and facade details
still require additional data. Project coordinates are east X, north Z in
metres from 40.366 N, 49.8395 E, with the local projection in build_city.js.
