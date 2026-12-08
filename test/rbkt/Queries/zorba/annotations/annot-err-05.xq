declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare namespace random = "https://zorba-processor.github.io/zorba/modules/random";

declare %ann:deterministic %ann:deterministic function random:random() as xs:integer external;


random:random()
