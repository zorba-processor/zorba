import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";
import module namespace file = "http://expath.org/ns/file";

variable $y := dctx:snapshot-id();
file:write-text("test.txt", "test");
$y, dctx:snapshot-id()