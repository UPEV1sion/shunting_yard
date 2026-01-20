# Shunting Yard Expression Parser

This Project implements a minimal infix-to-postfix (Reverse Polish Notation) converter using Dijkstra's Shunting Yard algorithm, written in C.
It supports basics arithmetic expressions with operator precedence and parenthesis.


## Supported Grammar
```bnf
epxr ::= term (("+" | "-") term)*
term ::= fact (("*" | "/" | "%") fact)*
fact ::= NUMBER | "(" expr ")"
```
