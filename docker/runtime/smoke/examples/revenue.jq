import module namespace dir = "https://zorba-processor.github.io/zorba/modules/directory";

for $o in dir:documents($dir:root, "xml")("content")//order
let $customer := string($o/@customer)
group by $customer
order by $customer
return {
  "customer" : $customer,
  "orders" : count($o),
  "total" : sum(for $t in $o/total return xs:integer($t))
}
