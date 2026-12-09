#!/bin/bash

echo "==> Compiling primary   tileset: indoor_center"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_center ./data/tilesets/primary/indoor_center/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: center_indoor_1f"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/center_indoor_1f ./data/tilesets/secondary/center_indoor_1f/porytiles_src ./data/tilesets/primary/indoor_center/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: center_indoor_2f"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/center_indoor_2f ./data/tilesets/secondary/center_indoor_2f/porytiles_src ./data/tilesets/primary/indoor_center/porytiles_src ./include/constants/metatile_behaviors.h
echo "==> Compiling primary   tileset: indoor_mart"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_mart ./data/tilesets/primary/indoor_mart/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: mart_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/mart_indoor ./data/tilesets/secondary/mart_indoor/porytiles_src ./data/tilesets/primary/indoor_mart/porytiles_src ./include/constants/metatile_behaviors.h
echo "==> Compiling primary   tileset: indoor_gatehouse"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_gatehouse ./data/tilesets/primary/indoor_gatehouse/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: placeholder"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/placeholder ./data/tilesets/secondary/placeholder/porytiles_src ./data/tilesets/primary/indoor_gatehouse/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_jubilife"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_jubilife ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_outdoor_twinleaf"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_outdoor_twinleaf ./data/tilesets/secondary/jubilife_outdoor_twinleaf/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondaryπ tileset: jubilife_outdoor_201"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_outdoor_201 ./data/tilesets/secondary/jubilife_outdoor_201/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_outdoor_verity"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_outdoor_verity ./data/tilesets/secondary/jubilife_outdoor_verity/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_outdoor_sandgem"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_outdoor_sandgem ./data/tilesets/secondary/jubilife_outdoor_sandgem/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_outdoor_jubilife"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_outdoor_jubilife ./data/tilesets/secondary/jubilife_outdoor_jubilife/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_outdoor_203"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_outdoor_203 ./data/tilesets/secondary/jubilife_outdoor_203/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_outdoor_204_south"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_outdoor_204_south ./data/tilesets/secondary/jubilife_outdoor_204_south/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_twinleaf"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_twinleaf ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_indoor_player"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_indoor_player ./data/tilesets/secondary/twinleaf_indoor_player/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_indoor_living"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_indoor_living ./data/tilesets/secondary/twinleaf_indoor_living/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_indoor_house"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_indoor_house ./data/tilesets/secondary/twinleaf_indoor_house/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_indoor_sandgem_living"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_indoor_sandgem_living ./data/tilesets/secondary/twinleaf_indoor_sandgem_living/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_indoor_helper"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_indoor_helper ./data/tilesets/secondary/twinleaf_indoor_helper/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_indoor_eterna"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_indoor_eterna ./data/tilesets/secondary/twinleaf_indoor_eterna/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_twinleaf_rival"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_twinleaf_rival ./data/tilesets/primary/indoor_twinleaf_rival/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_rival_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_rival_indoor ./data/tilesets/secondary/twinleaf_rival_indoor/porytiles_src ./data/tilesets/primary/indoor_twinleaf_rival/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_sandgem_lab"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_sandgem_lab ./data/tilesets/primary/indoor_sandgem_lab/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: sandgem_lab_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/sandgem_lab_indoor ./data/tilesets/secondary/sandgem_lab_indoor/porytiles_src ./data/tilesets/primary/indoor_sandgem_lab/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_jubilife"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_jubilife ./data/tilesets/primary/indoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_indoor_tower"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_indoor_tower ./data/tilesets/secondary/jubilife_indoor_tower/porytiles_src ./data/tilesets/primary/indoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_indoor_school"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_indoor_school ./data/tilesets/secondary/jubilife_indoor_school/porytiles_src ./data/tilesets/primary/indoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_oreburgh"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_oreburgh ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_outdoor_north"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_outdoor_north ./data/tilesets/secondary/oreburgh_outdoor_north/porytiles_src ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_outdoor_south"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_outdoor_south ./data/tilesets/secondary/oreburgh_outdoor_south/porytiles_src ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_outdoor_207"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_outdoor_207 ./data/tilesets/secondary/oreburgh_outdoor_207/porytiles_src ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_oreburgh_gym"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_oreburgh_gym ./data/tilesets/primary/indoor_oreburgh_gym/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_gym_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_gym_indoor ./data/tilesets/secondary/oreburgh_gym_indoor/porytiles_src ./data/tilesets/primary/indoor_oreburgh_gym/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: cave_coronet_south"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/cave_coronet_south ./data/tilesets/primary/cave_coronet_south/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: coronet_south_cave_ravaged"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/coronet_south_cave_ravaged ./data/tilesets/secondary/coronet_south_cave_ravaged/porytiles_src ./data/tilesets/primary/cave_coronet_south/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: cave_oreburgh"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/cave_oreburgh ./data/tilesets/primary/cave_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_cave_mine"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_cave_mine ./data/tilesets/secondary/oreburgh_cave_mine/porytiles_src ./data/tilesets/primary/cave_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_204"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_204 ./data/tilesets/primary/outdoor_204/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: 204_outdoor_north"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/204_outdoor_north ./data/tilesets/secondary/204_outdoor_north/porytiles_src ./data/tilesets/primary/outdoor_204/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_floaroma"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_floaroma ./data/tilesets/primary/outdoor_floaroma/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: floaroma_outdoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/floaroma_outdoor ./data/tilesets/secondary/floaroma_outdoor/porytiles_src ./data/tilesets/primary/outdoor_floaroma/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_205"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_205 ./data/tilesets/primary/outdoor_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: 205_outdoor_205_south_a"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/205_outdoor_205_south_a ./data/tilesets/secondary/205_outdoor_205_south_a/porytiles_src ./data/tilesets/primary/outdoor_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: 205_outdoor_205_south_b"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/205_outdoor_205_south_b ./data/tilesets/secondary/205_outdoor_205_south_b/porytiles_src ./data/tilesets/primary/outdoor_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: 205_outdoor_windworks"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/205_outdoor_windworks ./data/tilesets/secondary/205_outdoor_windworks/porytiles_src ./data/tilesets/primary/outdoor_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: 205_outdoor_meadow"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/205_outdoor_meadow ./data/tilesets/secondary/205_outdoor_meadow/porytiles_src ./data/tilesets/primary/outdoor_205/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_sunyshore"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_sunyshore ./data/tilesets/primary/indoor_sunyshore/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: sunyshore_indoor_house"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/sunyshore_indoor_house ./data/tilesets/secondary/sunyshore_indoor_house/porytiles_src ./data/tilesets/primary/indoor_sunyshore/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_windworks"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_windworks ./data/tilesets/primary/indoor_windworks/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: windworks_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/windworks_indoor ./data/tilesets/secondary/windworks_indoor/porytiles_src ./data/tilesets/primary/indoor_windworks/porytiles_src ./include/constants/metatile_behaviors.h

# SKIP indoor_forest, as it uses triple-layer metatile config that porytiles-legacy does not support
# echo "==> Compiling primary   tileset: indoor_forest"
# porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_forest ./data/tilesets/primary/indoor_forest/porytiles_src ./include/constants/metatile_behaviors.h

# SKIP outdoor_eterna and secondaries, recompile would affect eterna_outdoor_211_west below
# echo "==> Compiling primary   tileset: outdoor_eterna"
# porytiles-legacy compile-primary -tiles-primary-override=384 -Wall -o ./data/tilesets/primary/outdoor_eterna ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# echo " -> Compiling secondary tileset: eterna_outdoor_north"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/eterna_outdoor_north ./data/tilesets/secondary/eterna_outdoor_north/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# echo " -> Compiling secondary tileset: eterna_outdoor_south"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/eterna_outdoor_south ./data/tilesets/secondary/eterna_outdoor_south/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# echo " -> Compiling secondary tileset: eterna_outdoor_205_north"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/eterna_outdoor_205_north ./data/tilesets/secondary/eterna_outdoor_205_north/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# SKIP eterna_outdoor_211_west, as it uses custom tile indices to align with map connection
# echo " -> Compiling secondary tileset: eterna_outdoor_211_west"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/eterna_outdoor_211_west ./data/tilesets/secondary/eterna_outdoor_211_west/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: cave_coronet_north"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/cave_coronet_north ./data/tilesets/primary/cave_coronet_north/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_eterna_gym"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_eterna_gym ./data/tilesets/primary/indoor_eterna_gym/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: eterna_gym_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/eterna_gym_indoor ./data/tilesets/secondary/eterna_gym_indoor/porytiles_src ./data/tilesets/primary/indoor_eterna_gym/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_cycle_shop"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_cycle_shop ./data/tilesets/primary/indoor_cycle_shop/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: cycle_shop_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/cycle_shop_indoor ./data/tilesets/secondary/cycle_shop_indoor/porytiles_src ./data/tilesets/primary/indoor_cycle_shop/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_galactic_eterna"
porytiles-legacy compile-primary -tiles-primary-override=384 -Wall -o ./data/tilesets/primary/indoor_galactic_eterna ./data/tilesets/primary/indoor_galactic_eterna/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: galactic_eterna_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/galactic_eterna_indoor ./data/tilesets/secondary/galactic_eterna_indoor/porytiles_src ./data/tilesets/primary/indoor_galactic_eterna/porytiles_src ./include/constants/metatile_behaviors.h
echo "==> Compiling primary   tileset: indoor_galactic_space"
porytiles-legacy compile-primary -tiles-primary-override=384 -Wall -o ./data/tilesets/primary/indoor_galactic_space ./data/tilesets/primary/indoor_galactic_space/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: galactic_space_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/galactic_space_indoor ./data/tilesets/secondary/galactic_space_indoor/porytiles_src ./data/tilesets/primary/indoor_galactic_space/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_206"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_206 ./data/tilesets/primary/outdoor_206/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: 206_outdoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/206_outdoor ./data/tilesets/secondary/206_outdoor/porytiles_src ./data/tilesets/primary/outdoor_206/porytiles_src ./include/constants/metatile_behaviors.h
