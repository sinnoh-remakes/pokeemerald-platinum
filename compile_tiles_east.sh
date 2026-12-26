#!/bin/bash

# echo "==> Compiling primary   tileset: outdoor_208"
# porytiles compile-tileset gTileset_Outdoor_208
# echo "==> Compiling secondary tileset: 208_outdoor"
# porytiles compile-tileset gTileset_208_Outdoor

echo "==> Compiling primary   tileset: outdoor_208"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_208/porytiles_bin ./data/tilesets/primary/outdoor_208/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: 208_outdoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/208_outdoor/porytiles_bin ./data/tilesets/secondary/208_outdoor/porytiles_src ./data/tilesets/primary/outdoor_208/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_hearthome"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_hearthome/porytiles_bin ./data/tilesets/primary/outdoor_hearthome/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: hearthome_outdoor_west"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/hearthome_outdoor_west/porytiles_bin ./data/tilesets/secondary/hearthome_outdoor_west/porytiles_src ./data/tilesets/primary/outdoor_hearthome/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: hearthome_outdoor_east"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/hearthome_outdoor_east/porytiles_bin ./data/tilesets/secondary/hearthome_outdoor_east/porytiles_src ./data/tilesets/primary/outdoor_hearthome/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: hearthome_outdoor_south"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/hearthome_outdoor_south/porytiles_bin ./data/tilesets/secondary/hearthome_outdoor_south/porytiles_src ./data/tilesets/primary/outdoor_hearthome/porytiles_src ./include/constants/metatile_behaviors.h
