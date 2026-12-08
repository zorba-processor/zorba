(: Listing only: the number of files dir:list reports (no parsing). :)
import module namespace dir = "https://zorba-processor.github.io/zorba/modules/directory";

count( dir:list( $dir:root ) )
