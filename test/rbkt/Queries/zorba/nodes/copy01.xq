import module namespace node = "https://zorba-processor.github.io/zorba/modules/node";

let $node :=
  <a>
    <b>
      <c/>
    </b>
  </a>
let $new-node := node:copy($node/b)
return ($node/b is $new-node, $new-node/parent::a)
