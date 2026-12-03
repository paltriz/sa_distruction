#!/bin/sh

M=$(dirname "$0")/../../tools/map; O=$1; mkdir -p "$O"
python3 $M/mkscene.py 8419 130 $O/hall8419.city
python3 $M/mkscene.py 8882 260 $O/excalibur.city
python3 $M/mkscene.py 8396 170 $O/sphinx.city
python3 $M/mkscene.py 6873 200 $O/tower6873.city
python3 $M/mkscene.py 8480 220 $O/caligula.city
python3 $M/mkscene.py 8663 200 $O/dragons.city
python3 $M/mkscene.py 8391 190 $O/ballys.city
python3 $M/mkscene.py 9484 200 $O/land9484.city
python3 $M/mkscene.py 5105 230 $O/docks5105.city

