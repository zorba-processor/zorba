(: Fixed per-query cost (compilation, module import, serialization) without
 : any file access. :)
import module namespace dir = "https://zorba-processor.github.io/zorba/modules/directory";

count( $dir:root )
