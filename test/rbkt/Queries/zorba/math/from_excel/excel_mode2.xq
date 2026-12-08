import module namespace
math="https://zorba-processor.github.io/zorba/modules/math";

math:mode((1, 3, 4, 2, "l"))

(:
Output: Error [ZXQP0021] Type promotion not possible: xs:string -> xs:double
:)
