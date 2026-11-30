#!/bin/bash

echo "==> Compiling primary   tileset: indoor_center"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_center ./data/tilesets/primary/indoor_center/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: common_center_1f"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/common_center_1f ./data/tilesets/secondary/common_center_1f/porytiles_src ./data/tilesets/primary/indoor_center/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: common_center_2f"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/common_center_2f ./data/tilesets/secondary/common_center_2f/porytiles_src ./data/tilesets/primary/indoor_center/porytiles_src ./include/constants/metatile_behaviors.h
echo "==> Compiling primary   tileset: indoor_mart"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_mart ./data/tilesets/primary/indoor_mart/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: common_mart"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/common_mart ./data/tilesets/secondary/common_mart/porytiles_src ./data/tilesets/primary/indoor_mart/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: gatehouse"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/gatehouse ./data/tilesets/primary/gatehouse/porytiles_src ./include/constants/metatile_behaviors.h
# placeholder is empty (every metatile is transparent), so it works as the secondary for any primary
echo " -> Compiling secondary tileset: placeholder"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/placeholder ./data/tilesets/secondary/placeholder/porytiles_src ./data/tilesets/primary/gatehouse/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_jubilife"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_jubilife ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf ./data/tilesets/secondary/twinleaf/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_201"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_201 ./data/tilesets/secondary/route_201/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: lake"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/lake ./data/tilesets/secondary/lake/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: sandgem"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/sandgem ./data/tilesets/secondary/sandgem/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife ./data/tilesets/secondary/jubilife/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_203"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_203 ./data/tilesets/secondary/route_203/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_204_south"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_204_south ./data/tilesets/secondary/route_204_south/porytiles_src ./data/tilesets/primary/outdoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_twinleaf"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_twinleaf ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_player"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_player ./data/tilesets/secondary/twinleaf_player/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_living"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_living ./data/tilesets/secondary/twinleaf_living/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_house"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_house ./data/tilesets/secondary/twinleaf_house/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: sandgem_living"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/sandgem_living ./data/tilesets/secondary/sandgem_living/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: sandgem_helper"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/sandgem_helper ./data/tilesets/secondary/sandgem_helper/porytiles_src ./data/tilesets/primary/indoor_twinleaf/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_twinleaf_rival"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_twinleaf_rival ./data/tilesets/primary/indoor_twinleaf_rival/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: twinleaf_rival"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/twinleaf_rival ./data/tilesets/secondary/twinleaf_rival/porytiles_src ./data/tilesets/primary/indoor_twinleaf_rival/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_sandgem_lab"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_sandgem_lab ./data/tilesets/primary/indoor_sandgem_lab/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: sandgem_lab"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/sandgem_lab ./data/tilesets/secondary/sandgem_lab/porytiles_src ./data/tilesets/primary/indoor_sandgem_lab/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_jubilife"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_jubilife ./data/tilesets/primary/indoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_tower"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_tower ./data/tilesets/secondary/jubilife_tower/porytiles_src ./data/tilesets/primary/indoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: jubilife_school"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/jubilife_school ./data/tilesets/secondary/jubilife_school/porytiles_src ./data/tilesets/primary/indoor_jubilife/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_oreburgh"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_oreburgh ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_north"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_north ./data/tilesets/secondary/oreburgh_north/porytiles_src ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_south"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_south ./data/tilesets/secondary/oreburgh_south/porytiles_src ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_207"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_207 ./data/tilesets/secondary/route_207/porytiles_src ./data/tilesets/primary/outdoor_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: gym_oreburgh"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/gym_oreburgh ./data/tilesets/primary/gym_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_gym"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_gym ./data/tilesets/secondary/oreburgh_gym/porytiles_src ./data/tilesets/primary/gym_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: cave_coronet_south"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/cave_coronet_south ./data/tilesets/primary/cave_coronet_south/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: ravaged_path"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/ravaged_path ./data/tilesets/secondary/ravaged_path/porytiles_src ./data/tilesets/primary/cave_coronet_south/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: cave_oreburgh"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/cave_oreburgh ./data/tilesets/primary/cave_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: oreburgh_mine"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/oreburgh_mine ./data/tilesets/secondary/oreburgh_mine/porytiles_src ./data/tilesets/primary/cave_oreburgh/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_route_204"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_route_204 ./data/tilesets/primary/outdoor_route_204/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_204_north"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_204_north ./data/tilesets/secondary/route_204_north/porytiles_src ./data/tilesets/primary/outdoor_route_204/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_floaroma"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_floaroma ./data/tilesets/primary/outdoor_floaroma/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: floaroma"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/floaroma ./data/tilesets/secondary/floaroma/porytiles_src ./data/tilesets/primary/outdoor_floaroma/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_route_205"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_route_205 ./data/tilesets/primary/outdoor_route_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_205_south_1"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_205_south_1 ./data/tilesets/secondary/route_205_south_1/porytiles_src ./data/tilesets/primary/outdoor_route_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_205_south_2"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_205_south_2 ./data/tilesets/secondary/route_205_south_2/porytiles_src ./data/tilesets/primary/outdoor_route_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: valley_windworks"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/valley_windworks ./data/tilesets/secondary/valley_windworks/porytiles_src ./data/tilesets/primary/outdoor_route_205/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: floaroma_meadow"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/floaroma_meadow ./data/tilesets/secondary/floaroma_meadow/porytiles_src ./data/tilesets/primary/outdoor_route_205/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_sunyshore"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_sunyshore ./data/tilesets/primary/indoor_sunyshore/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: sunyshore_house"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/sunyshore_house ./data/tilesets/secondary/sunyshore_house/porytiles_src ./data/tilesets/primary/indoor_sunyshore/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_windworks"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_windworks ./data/tilesets/primary/indoor_windworks/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: valley_windworks_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/valley_windworks_indoor ./data/tilesets/secondary/valley_windworks_indoor/porytiles_src ./data/tilesets/primary/indoor_windworks/porytiles_src ./include/constants/metatile_behaviors.h

# SKIP indoor_forest, as it uses triple-layer metatile config that porytiles-legacy does not support
# echo "==> Compiling primary   tileset: indoor_forest"
# porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_forest ./data/tilesets/primary/indoor_forest/porytiles_src ./include/constants/metatile_behaviors.h

# echo "==> Compiling primary   tileset: outdoor_eterna"
# porytiles-legacy compile-primary -tiles-primary-override=384 -Wall -o ./data/tilesets/primary/outdoor_eterna ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# echo " -> Compiling secondary tileset: eterna_north"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/eterna_north ./data/tilesets/secondary/eterna_north/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# echo " -> Compiling secondary tileset: eterna_south"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/eterna_south ./data/tilesets/secondary/eterna_south/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# echo " -> Compiling secondary tileset: route_205_north"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/route_205_north ./data/tilesets/secondary/route_205_north/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h
# SKIP route_211_west, as it uses custom tile indices to align with map connection
# echo " -> Compiling secondary tileset: route_211_west"
# porytiles-legacy compile-secondary -tiles-primary-override=384 -Wall -o ./data/tilesets/secondary/route_211_west ./data/tilesets/secondary/route_211_west/porytiles_src ./data/tilesets/primary/outdoor_eterna/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_cycle_shop"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/indoor_cycle_shop ./data/tilesets/primary/indoor_cycle_shop/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: cycle_shop"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/cycle_shop ./data/tilesets/secondary/cycle_shop/porytiles_src ./data/tilesets/primary/indoor_cycle_shop/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: indoor_galactic_eterna"
porytiles-legacy compile-primary -tiles-primary-override=384 -Wall -o ./data/tilesets/primary/indoor_galactic_eterna ./data/tilesets/primary/indoor_galactic_eterna/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: galactic_eterna_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/galactic_eterna_indoor ./data/tilesets/secondary/galactic_eterna_indoor/porytiles_src ./data/tilesets/primary/indoor_galactic_eterna/porytiles_src ./include/constants/metatile_behaviors.h
echo "==> Compiling primary   tileset: indoor_galactic_space"
porytiles-legacy compile-primary -tiles-primary-override=384 -Wall -o ./data/tilesets/primary/indoor_galactic_space ./data/tilesets/primary/indoor_galactic_space/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: galactic_space_indoor"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/galactic_space_indoor ./data/tilesets/secondary/galactic_space_indoor/porytiles_src ./data/tilesets/primary/indoor_galactic_space/porytiles_src ./include/constants/metatile_behaviors.h

echo "==> Compiling primary   tileset: outdoor_route_206"
porytiles-legacy compile-primary -Wall -o ./data/tilesets/primary/outdoor_route_206 ./data/tilesets/primary/outdoor_route_206/porytiles_src ./include/constants/metatile_behaviors.h
echo " -> Compiling secondary tileset: route_206"
porytiles-legacy compile-secondary -Wall -o ./data/tilesets/secondary/route_206 ./data/tilesets/secondary/route_206/porytiles_src ./data/tilesets/primary/outdoor_route_206/porytiles_src ./include/constants/metatile_behaviors.h
