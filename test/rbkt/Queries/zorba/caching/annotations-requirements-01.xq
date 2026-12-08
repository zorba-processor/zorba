declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare %an:exclude-from-cache-key(1) function local:foo($x as xs:integer)
{
};

1