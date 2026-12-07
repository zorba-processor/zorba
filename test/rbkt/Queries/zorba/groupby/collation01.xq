

for $x in ("AA", "aa")
group by $x collation "https://zorba-processor.github.io/zorba/collations/SECONDARY/en/EN", $x
return <res>{$x}</res>
,
"
"
,
for $x in ("AA", "aa")
group by $x, $x collation "https://zorba-processor.github.io/zorba/collations/SECONDARY/en/EN"
return <res>{$x}</res>
,
"
"
