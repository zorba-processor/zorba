declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";
import module namespace debug = "https://zorba-processor.github.io/zorba/modules/util-tests";

debug:test-04-cache(debug:non-seeakable-streamable-string(), {debug:non-seeakable-streamable-string() : debug:non-seeakable-streamable-string()}),
debug:test-04-cache(debug:non-seeakable-streamable-string(), {debug:non-seeakable-streamable-string() : debug:non-seeakable-streamable-string()})
