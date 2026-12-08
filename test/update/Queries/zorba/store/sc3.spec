State: sc3_ex1
Options: {https://zorba-processor.github.io/zorba/options/features}disable=http-uri-resolution
Args: 
-x
input-context:=$UPDATE_SRC_DIR/Queries/zorba/store/meat_poultry.csv
Error: http://www.w3.org/2005/xqt-errors:XQST0059
State: sc3_ex2
State: sc3_ex3
Compare sc3_ex3.xml.res Text
