(: Full scan: lists and parses every document; the number parsed without
 : error. :)
import module namespace dir = "https://zorba-processor.github.io/zorba/modules/directory";

count( for $d in dir:documents( $dir:root )
       where exists( $d( "content" ) )
       return $d )
