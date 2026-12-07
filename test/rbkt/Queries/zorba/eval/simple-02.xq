import module namespace refl = "https://zorba-processor.github.io/zorba/modules/reflection";

for $i in 1 to 3
return refl:eval($i||"+"||$i)