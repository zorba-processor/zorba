(: The domain of a window clause. :)
declare namespace opt = "https://zorba-processor.github.io/zorba/options/optimizer";
declare option opt:enable "for-serialization-only";
declare variable $g := 1 to 6;

for tumbling window $w in $g
    start at $s when fn:true()
    end at $e when $e - $s eq 1
return fn:sum($w)
