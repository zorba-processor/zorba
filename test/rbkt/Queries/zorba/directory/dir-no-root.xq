(: Without a root argument or a binding for $dir:root there is nothing to
 : read. :)
import module namespace dir = "https://zorba-processor.github.io/zorba/modules/directory";

dir:list($dir:root)
