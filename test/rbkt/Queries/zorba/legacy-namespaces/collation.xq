(: A collation URI under a former base is the collation under the current
   one, as default collation and as argument. :)
declare default collation "http://zorba.io/collations/SECONDARY/en/EN";

"apple" = "APPLE",
compare("Strasse", "STRASSE", "http://www.zorba.io/collations/SECONDARY/en/EN"),
default-collation()
