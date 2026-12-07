declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

{
  %ann:assignable variable $var := 3;

  $var := 5;
  $var
}
