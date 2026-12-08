# Appendix A: Grammar

This appendix is a descriptive EBNF grammar for Darm v0.1. It is intended for
implementers and tooling authors; the prose chapters are normative where the
grammar is ambiguous.

## Notational conventions

- `{ X }` — zero or more repetitions of `X`.
- `[ X ]` — zero or one occurrence of `X`.
- `X | Y` — alternative.
- `"text"` — a literal token.
- `UPPER` — a token class produced by the lexer.
- Terminals are not repeated if obvious from context.

The lexer produces `NEWLINE`, `INDENT`, and `DEDENT` tokens:

- `NEWLINE` ends a logical line. Newlines inside `(`, `[`, or `{` are ignored,
  as are newlines after a binary operator, an assignment operator, a comma, or
  the `where` keyword.
- `INDENT` and `DEDENT` are inserted when a block opens or closes. A block is
  opened by a `:` at the end of a line.

Comments are removed before parsing.

## Program and items

```ebnf
program        = { NEWLINE | item } EOF ;

item           = { attribute } item_body ;

item_body      = use_decl
               | mod_decl
               | fn_decl
               | struct_decl
               | enum_decl
               | trait_decl
               | impl_decl
               | const_decl
               | type_alias ;

attribute      = "#" "[" attr_path [ "(" [ attr_args ] ")" ] "]" NEWLINE ;
attr_path      = path ;
attr_args      = attr_arg { "," attr_arg } [ "," ] ;
attr_arg       = IDENT [ ":" ( IDENT | literal ) ]
               | literal
               | IDENT "(" [ attr_args ] ")"
               ;

use_decl       = [ "pub" ] "use" use_path NEWLINE ;
use_path       = use_prefix [ "::" "*" ] ;
use_prefix     = use_segment { "::" use_segment } ;
use_segment    = IDENT [ "as" IDENT ]
               | "{" use_prefix { "," use_prefix } [ "," ] "}" ;

mod_decl       = [ "pub" ] "mod" IDENT ( block | NEWLINE ) ;

fn_decl        = [ "pub" ] "fn" IDENT [ generics ] "(" [ params ] ")"
                 [ "->" type ] [ where_clause ] block ;
params         = param { "," param } [ "," ] ;
param          = "self"
               | "&" [ lifetime ] [ "mut" ] "self"
               | [ "mut" ] IDENT ":" type ;

generics       = "<" generic_param { "," generic_param } [ "," ] ">" ;
generic_param  = lifetime | IDENT [ ":" bounds ] ;
where_clause   = "where" bound { "," bound } ;
bounds         = bound { "+" bound } ;
bound          = path [ "<" type_args ">" ] ;

block          = ":" NEWLINE INDENT { statement } DEDENT ;
statement      = let_stmt | expr_stmt | item ;

let_stmt       = "let" pattern [ ":" type ] [ "=" expr ] NEWLINE ;
expr_stmt      = expr NEWLINE ;

struct_decl    = [ "pub" ] "struct" IDENT [ generics ] [ where_clause ]
                 ( ":" NEWLINE INDENT { field } DEDENT | NEWLINE ) ;
field          = { attribute } [ "pub" ] IDENT ":" type NEWLINE ;

enum_decl      = [ "pub" ] "enum" IDENT [ generics ] [ where_clause ]
                 ":" NEWLINE INDENT { variant } DEDENT ;
variant        = { attribute } IDENT [ variant_fields ] NEWLINE ;
variant_fields = "(" [ type { "," type } [ "," ] ] ")"
               | "{" [ field_def { "," field_def } [ "," ] ] "}" ;
field_def      = IDENT ":" type ;

trait_decl     = [ "pub" ] "trait" IDENT [ generics ] [ ":" bounds ]
                 [ where_clause ] ":" NEWLINE INDENT { trait_item } DEDENT ;
trait_item     = { attribute }
                 ( fn_sig | fn_decl | const_decl | type_alias ) ;
fn_sig         = "fn" IDENT [ generics ] "(" [ params ] ")" [ "->" type ]
                 [ where_clause ] NEWLINE ;

impl_decl      = "impl" [ generics ] type [ "for" type ] [ where_clause ]
                 ":" NEWLINE INDENT { { attribute } fn_decl } DEDENT ;

const_decl     = [ "pub" ] "const" IDENT ":" type "=" expr NEWLINE ;
type_alias     = [ "pub" ] "type" IDENT [ generics ] "=" type NEWLINE ;
```

Notes:

- A unit struct is `struct Name` followed by `NEWLINE`.
- A tuple struct (`struct Name(Type)`) is not part of v0.1.
- Trait items have no visibility modifier; they are public by definition.
- `impl` blocks may contain only functions in v0.1.
- `#[test]` functions appear as ordinary function items.

## Expressions

Precedence is encoded by the grammar levels below. All binary levels are
left-associative except comparison and range, which are non-associative.

```ebnf
expr           = assign_expr ;

assign_expr    = range_expr [ assign_op assign_expr ] ;
assign_op      = "=" | "+=" | "-=" | "*=" | "/=" | "%="
               | "&=" | "|=" | "^=" | "<<=" | ">>=" ;

range_expr     = or_expr [ ( ".." | "..=" ) or_expr ] ;
or_expr        = and_expr { "||" and_expr } ;
and_expr       = cmp_expr { "&&" cmp_expr } ;
cmp_expr       = bitor_expr [ cmp_op bitor_expr ] ;
cmp_op         = "==" | "!=" | "<" | "<=" | ">" | ">=" ;
bitor_expr     = bitxor_expr { "|" bitxor_expr } ;
bitxor_expr    = bitand_expr { "^" bitand_expr } ;
bitand_expr    = shift_expr { "&" shift_expr } ;
shift_expr     = add_expr { ( "<<" | ">>" ) add_expr } ;
add_expr       = mul_expr { ( "+" | "-" ) mul_expr } ;
mul_expr       = cast_expr { ( "*" | "/" | "%" ) cast_expr } ;
cast_expr      = unary_expr { "as" type } ;
unary_expr     = ( "-" | "!" | "&" [ lifetime ] [ "mut" ] | "*" ) unary_expr
               | postfix_expr ;

postfix_expr   = primary { postfix_op } ;
postfix_op     = "(" [ args ] ")"
               | "[" expr "]"
               | "." ( IDENT | INTEGER )
               | "?"
               | "::" "<" type_args ">" ;

args           = expr { "," expr } [ "," ] ;

primary        = literal
               | path [ struct_body ]
               | "(" [ expr { "," expr } [ "," ] ] ")"
               | "[" [ expr { "," expr } [ "," ] ] "]"
               | "[" expr ";" expr "]"
               | if_expr
               | match_expr
               | loop_expr
               | while_expr
               | for_expr
               | labeled_expr
               | spawn_expr
               | closure
               | "return" [ expr ]
               | "break" [ lifetime ] [ expr ]
               | "continue" [ lifetime ]
               | "self"
               ;

struct_body    = "{" [ field_init { "," field_init } [ "," ] ] "}" ;
field_init     = IDENT [ ":" expr ] ;

if_expr        = "if" if_cond block { "elif" if_cond block } [ "else" block ] ;
if_cond        = expr | "let" pattern "=" expr ;

while_expr     = "while" if_cond block ;
loop_expr      = "loop" block ;
for_expr       = "for" pattern "in" expr block ;
labeled_expr   = lifetime ":" ( loop_expr | while_expr | for_expr ) ;

match_expr     = "match" expr ":" NEWLINE INDENT { match_arm } DEDENT ;
match_arm      = pattern [ "if" expr ] "=>"
                 ( expr NEWLINE | NEWLINE INDENT { statement } DEDENT ) ;

spawn_expr     = "spawn" "move" block ;

closure        = "|" [ closure_params ] "|" [ "->" type ]
                 ( block | expr ) ;
closure_params = closure_param { "," closure_param } [ "," ] ;
closure_param  = [ "mut" ] IDENT [ ":" type ] ;
```

Lexer note: `||` is a single token for logical OR, but in prefix position it
opens an empty closure (for example `|| 42`). The parser resolves this by
position.

## Paths and types

```ebnf
path           = path_seg { "::" path_seg } ;
path_seg       = IDENT | "crate" | "super" | "self" | "Self" ;

type_args      = type { "," type } [ "," ] ;

type           = "&" [ lifetime ] [ "mut" ] type
               | "(" [ type { "," type } [ "," ] ] ")"
               | "[" type ";" expr "]"
               | "[" type "]"
               | "dyn" bounds
               | "impl" bounds
               | "fn" "(" [ type { "," type } [ "," ] ] ")" [ "->" type ]
               | "!"
               | path [ "<" type_args ">" ] ;

lifetime       = "'" IDENT ;
```

## Patterns

```ebnf
pattern        = single_pattern { "|" single_pattern } ;

single_pattern = "_"
               | literal
               | "(" [ pattern_list ] ")"
               | "[" [ pattern_list ] "]"
               | path [ "(" [ pattern_list ] ")"
                      | "{" [ field_pattern { "," field_pattern } [ "," ] ] "}" ]
               | IDENT [ "@" pattern ]
               | range_pattern
               | "&" [ "mut" ] pattern ;

pattern_list   = pattern { "," pattern } [ "," ]
               | pattern ".." ;

field_pattern  = IDENT [ ":" pattern ] | ".." ;
range_pattern  = literal ( ".." | "..=" ) literal ;
```

Notes:

- An identifier pattern binds a new name. A path pattern names a variant or a
  constant; the resolver decides.
- `..` inside a tuple, array, struct, or variant pattern matches the remaining
  elements. It may appear at most once per level.
- Or-patterns are not allowed at the top level of a `let`, because the binding
  must be irrefutable; the compiler reports `E0613`.

## Literals

```ebnf
literal        = INTEGER | FLOAT | CHAR | STRING | RAW_STRING
               | "true" | "false" ;
```

The concrete lexical forms are defined in
[Lexical Structure](02-lexical-structure.md#literals).

## Tokens

```ebnf
IDENT          = XID_Start { XID_Continue } | "_" { XID_Continue } ;
INTEGER        = /* see Lexical Structure */ ;
FLOAT          = /* see Lexical Structure */ ;
CHAR           = "'" ( escape | any scalar value except "'" and newline ) "'" ;
STRING         = '"' { escape | any scalar value except '"' and newline } '"' ;
RAW_STRING     = 'r' '#'* '"' { any character } '"' '#'* ;
NEWLINE        = /* logical end of line */ ;
INDENT         = /* indentation increase */ ;
DEDENT         = /* indentation decrease */ ;
EOF            = /* end of input */ ;
```

## What is deliberately omitted

- No macros, no token pasting, no compile-time source generation.
- No `unsafe` blocks, raw pointers, or inline assembly.
- No async/await, generators, or `yield`.
- No class or inheritance syntax; traits and composition cover those use cases.
- No variadic function declarations; variadic output functions are compiler
  intrinsics.
- No labels on blocks other than loops.
- No `switch` fallthrough.

These omissions are part of the design, not gaps in the grammar. See
[Appendix D](appendix-d-compatibility.md) for how reserved syntax may be used in
future editions.
