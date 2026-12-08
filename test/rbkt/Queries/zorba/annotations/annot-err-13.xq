declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:assignable %ann:assignable variable $var := 3;

$var := 5;
$var