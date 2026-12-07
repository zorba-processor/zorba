import module namespace id = "https://zorba-processor.github.io/zorba/modules/reference";

variable $node:=<root><child>text</child></root>;

variable $before-currentid:=id:reference($node);
variable $got:=id:reference($node);
variable $after:=id:reference($node);

<result>
<before>{fn:string-length($before-currentid)}</before>
<after>{fn:string-length($got)}</after>
<stable>{$got eq $after}</stable>
</result>