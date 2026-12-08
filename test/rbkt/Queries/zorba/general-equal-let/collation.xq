(: General = against a LET var under a default collation that is not the
   codepoint one: strings equal under it but not byte for byte are found. :)
declare default collation "https://zorba-processor.github.io/zorba/collations/SECONDARY/en/EN";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare %an:nondeterministic function local:keys()
{
  ("Apple", "pear", "PLUM")
};

string-join(
  let $keys := local:keys()
  for $p in ("apple", "PEAR", "plum", "fig", "APPLE")
  return string($p = $keys),
  " ")
