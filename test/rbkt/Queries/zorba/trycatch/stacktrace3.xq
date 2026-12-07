declare namespace zerr = "https://zorba-processor.github.io/zorba/errors";

try
{
  1 div 0
} catch * {
  $zerr:stack-trace
}
