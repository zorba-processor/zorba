import module namespace r = "https://zorba-processor.github.io/zorba/modules/random";

count((for $i in 1 to 10 return r:random(10), r:random())) eq 101
