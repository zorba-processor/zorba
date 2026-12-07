import module namespace
math="https://zorba-processor.github.io/zorba/modules/math";

for $quart in 0 to 4
return math:quartile(5, $quart)
