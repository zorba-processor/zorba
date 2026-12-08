import module namespace debug = "https://zorba-processor.github.io/zorba/modules/util-tests";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

debug:test-05-cache(false, error(xs:QName("debug:ERR"), "ERR")),
debug:test-05-sd(false, error(xs:QName("debug:ERR"), "ERR")),
try {debug:test-05-cache(true, error(xs:QName("debug:ERR"), "ERR"))} catch * {"ERR"},
try {debug:test-05-sd(true, error(xs:QName("debug:ERR"), "ERR"))} catch * {"ERR"}