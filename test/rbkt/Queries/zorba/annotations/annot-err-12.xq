declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:nonassignable %ann:nonassignable variable $var := 3;

$var := 5;
$var