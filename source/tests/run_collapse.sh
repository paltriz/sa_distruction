#!/bin/sh

H=$1; D=$2; bad=0
t() { m=$1; shift; $H $D/$m.bin -collapse "$@" | tail -1 | grep -q " ok$" || { echo "FAILED: $m $*"; $H $D/$m.bin -collapse "$@" | head -6; bad=1; }; }
t shed falls 7-9 3.6             
t house falls 11-13 4.6          
t block falls 22-24 12           
t hall falls 24-25 5.5            
t viaduct falls 12-18 5          
t gate falls 7-10 4              
t landhouse stays 11-14 4.6      
t twohouses falls 11-13 4.6 -20 0 
t house falls 11-13 4.6 -rot      
t house falls 11-13 4.6 -lodmodel        
t house falls 11-13 4.6 -lodmodel -rot
t block falls 22-24 12 -lodmodel
t landhouse stays 11-14 4.6 -rot
t block falls 22-24 12 -limit 16000   
t block falls 22-24 12 -limit 11000   
t block falls 22-24 12 -limit 9000    
t block falls 22-24 12 -limit 8000    
t block falls 22-24 12 -limit 6500    
t walls stays 0 5                
t cliff stays 0 5                
t arch stays 0 5                 
t house stays 0 5 -tex Des_RockY1       
t house falls 11-13 4.6 -tex ws_sandstone2  
t tunnel stays 0 4                
t tunnelhigh stays 0 4            
t underbridge falls 12-18 5        
t deckonly stays 0 5             
t house falls 11-13 4.6 -f5      
t block falls 22-24 12 -f5

t house falls 11-13 4.6 -lean hit           
t block falls 22-24 12 -lean hit
t house falls 11-13 4.6 -rot -lean hit
t closehouses falls 11-14 4.6 -20 -0.5      
t house falls 11-13 4.6 -nb -lean noty     
t yardhouse falls 11-13 4.6 -lean none      
t shop falls 15-18 3.3                      
t slab stays 0 2.0                          
t roofhit falls 11-14 4.6                   
t blockhigh falls 22-24 12                  
t tower falls 23-24 20 -pieces 300          

t house falls 11-13 4.6 -nblow -lean onto   
t house falls 1-1 4.6 -chain                
t block falls 1-1 12 -chain
t house falls 11-13 4.6 -podium             
t sunkhouse falls 11-13 4.6 -floor 0        
t forecourt falls 1-1 4.6 0 12 -chain       
t forecourt falls 11-13 4.6 0 12            
t house falls 11-13 4.6 -low     
t edgehouse_void stays 11-14 4.6      

t farhouses falls 11-13 4.6 -40 -8         
t openhall falls 20-24 5 -floor 0 -hole -17 -11 17 11   
t openhall falls 1-1 5 -floor 0 -hole -17 -11 17 11 -chain
t bigwall falls 10-14 12                   
t farfront falls 11-13 4.6 -40 -8          
t slabhall_void stays 20-24 5              
t onewallblock falls 20-24 5               

r() { $H $D/$1.bin -rocket $2 $3 $4 $5 $6 $7 $8 - $9 | tail -1 | grep -q " ok$" || { echo "FAILED: $1 rocket (reported up to $9 m behind the wall)"; $H $D/$1.bin -rocket $2 $3 $4 $5 $6 $7 $8 - $9 | grep -a FAIL | head -4; bad=1; }; }
r block 14 15 2 18 60 6 14 1.6
r block 14 15 2 18 60 6 14 0
r house 12 6 1 3 40 4 9 1.2

$H $D/ball.bin -ball | tail -1 | grep -q " ok$" || { echo "FAILED: ball"; $H $D/ball.bin -ball | grep -a FAIL | head -4; bad=1; }
[ $bad = 0 ] && echo "collapse scenes: all ok"
exit $bad
