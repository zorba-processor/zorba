import module namespace ref  = "https://zorba-processor.github.io/zorba/modules/reflection";
import module namespace rand = "https://zorba-processor.github.io/zorba/modules/random";

declare variable $name as xs:QName := fn:QName('https://zorba-processor.github.io/zorba/modules/random', 'random');

count( ref:invoke($name) ) > 0
