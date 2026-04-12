# Shunting Yard Expression Parser

This Project implements a minimal infix-to-postfix (Reverse Polish Notation) converter using [Dijkstra's Shunting Yard algorithm](https://en.wikipedia.org/wiki/Shunting_yard_algorithm), written in C.
It supports basics arithmetic expressions with operator precedence and parenthesis.


## Supported Grammar
```bnf
expr  ::= term (("+" | "-") term)*

term  ::= fact (("*" | "/" | "%") fact)*

fact  ::= unary ("^" unary)*

unary ::= ("neg")? prim

prim  ::= NUM
        | NAME
        | FUNC "(" expr ")"
        | "(" expr ")"

FUNC  ::= "sin" | "cos" | "tan" | "asin" | "acos" | "atan"
NUM   ::= [0-9]+
NAME  ::= [a-zA-Z][a-zA-Z0-9]*
```
