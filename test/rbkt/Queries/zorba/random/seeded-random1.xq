import module namespace r = "https://zorba-processor.github.io/zorba/modules/random";

declare namespace zerr = "https://zorba-processor.github.io/zorba/errors";
declare namespace err = "http://www.w3.org/2005/xqt-errors";

count(r:seeded-random(1, 2)) eq 2,

try
{
  r:seeded-random(-1, 1)
} catch zerr:ZXQD0004
{
  $err:description
},

r:seeded-random(1, -1)
