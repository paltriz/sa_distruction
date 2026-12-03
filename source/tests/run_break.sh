#!/bin/sh

export HOST_NOROOM=1      
H=$1; D=$2; bad=0
t() { $H $D/$1.bin -break $2 $3 $4 $5 | tail -1 | grep -q " ok$" || { echo "FAILED: $1 $2 x$3"; $H $D/$1.bin -break $2 $3 $4 $5 | head -5; bad=1; }; }
s() { $H $D/$1.bin -stressbox | tail -1 | grep -q " ok$" || { echo "FAILED: $1 stress"; $H $D/$1.bin -stressbox | head -5; bad=1; }; }
t hangar through 1 3        
t hangar_thin through 1 3   
t skinroof hollow 1 0       
t skin bowl 1 0             
t bridge bowl 1 0           
t bridge through 3 50       
t deck through 1 50 1.2     
t deck nothing 1 0          
t wall through 1 50 1.2     
t billboard through 2 3     
t hangar nc-through 1 3     
t skin nc-through 1 3
t skin nc-nothing 1 0
t skinroof nc-through 1 3
t bridge nc-through 3 50
t wall nc-through 1 50
t grid40 nc-nothing 1 0     
t fine nc-nothing 1 0
t grid40 bowl 1 0
s bridge                    
s hangar
s wall
$H $D/grid40.bin -tunnels | tail -1 | grep -q " ok$" || { echo "FAILED: tunnels"; $H $D/grid40.bin -tunnels | head -5; bad=1; }   
$H $D/grid40.bin -menu | tail -1 | grep -q " ok$" || { echo "FAILED: menu"; $H $D/grid40.bin -menu | head -5; bad=1; }   
$H $D/grid40.bin -under | tail -1 | grep -q " ok$" || { echo "FAILED: under"; $H $D/grid40.bin -under | head -5; bad=1; }   
for g in grid40 hangar bridge skin; do $H $D/$g.bin -reset | tail -1 | grep -q " ok$" || { echo "FAILED: reset $g"; $H $D/$g.bin -reset | head -5; bad=1; }; done   
for g in deck wall hangar; do $H $D/$g.bin -grave | tail -1 | grep -q " ok$" || { echo "FAILED: grave $g"; $H $D/$g.bin -grave | head -5; bad=1; }; done   
$H -shadows | tail -1 | grep -q " ok$" || { echo "FAILED: shadows"; $H -shadows | head -5; bad=1; }   
[ $bad = 0 ] && echo "break scenes: all ok"
exit $bad
