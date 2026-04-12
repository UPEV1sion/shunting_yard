#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>

#define ARENA_IMPLEMENTATION
#include "arena.h"

static Arena *arena; 

#define MAXTOK 1024

#define ARRAY_LEN(a) (sizeof(a)/sizeof(a[0]))

typedef enum {
    TOK_NUM,
    TOK_ADD,
    TOK_SUB,
    TOK_MUL,
    TOK_DIV,
    TOK_MOD,
    TOK_EXP,
    TOK_NAME,
    TOK_SIN,
    TOK_COS,
    TOK_TAN,
    TOK_ASIN,
    TOK_ACOS,
    TOK_ATAN,
    TOK_NEG,
    TOK_INVALID,
    TOK_OPAREN,
    TOK_CPAREN,
    TOK_EOF,
} TokenType;

typedef struct {
    TokenType type;
    const char *lexeme;
} Token;

static const struct {
    TokenType type;
    const char *lit;
} LIT_TOKENS[] = {
    {TOK_NEG, "neg"},
    {TOK_SIN, "sin"},
    {TOK_COS, "cos"},
    {TOK_TAN, "tan"},
    {TOK_ASIN, "asin"},
    {TOK_ACOS, "acos"},
    {TOK_ATAN, "atan"},
};

typedef struct {
    FILE *input;
    size_t bol;
    size_t cur;
    size_t row;
    int cur_char;
    Token *cur_tok;
} Lexer;

int lexer_drop_char(Lexer *lexer)
{
    if(lexer->cur_char == EOF) return EOF;
    lexer->cur_char = getc(lexer->input);
    lexer->cur++;   
    if(lexer->cur_char == '\n')
    {
        lexer->bol = lexer->cur;
        lexer->row++;
    }

    return lexer->cur_char;
}

void lexer_trim_left(Lexer *lexer)
{
    while(isspace(lexer->cur_char)) lexer_drop_char(lexer);
}

Token* token_new(const TokenType type, const char *lexeme)
{
    Token *token = arena_alloc(arena, sizeof(Token));
    assert(token);
    token->type = type;
    token->lexeme = arena_strdup(arena, lexeme);
    assert(token->lexeme);
    return token;
}

Token* lexer_next_tok(Lexer *lexer)
{
    lexer_trim_left(lexer);

    switch(lexer->cur_char)
    {
        case '+': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_ADD, "+");
        case '-': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_SUB, "-");
        case '*': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_MUL, "*");
        case '/': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_DIV, "/");
        case '%': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_MOD, "%");
        case '^': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_EXP, "^");
        case '(': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_OPAREN, "(");
        case ')': lexer_drop_char(lexer); return lexer->cur_tok = token_new(TOK_CPAREN, ")");
        case EOF: return lexer->cur_tok = token_new(TOK_EOF, "");
        default: break; 
    }

    char buf[MAXTOK];
    size_t len = 0;
    
    if(isalpha(lexer->cur_char))
    {
        do
        {
            buf[len++] = (char) lexer->cur_char;
            lexer_drop_char(lexer);
        } while(isalnum(lexer->cur_char) && len < MAXTOK);
        buf[len] = 0;

        for(size_t i = 0; i < ARRAY_LEN(LIT_TOKENS); ++i)
        {
            if(0 == strcmp(LIT_TOKENS[i].lit, buf))
            {
                return lexer->cur_tok = token_new(LIT_TOKENS[i].type, buf);
            }
        }         

        return lexer->cur_tok = token_new(TOK_NAME, buf);
    }

    if(isdigit(lexer->cur_char))
    {
        do
        {
            buf[len++] = (char) lexer->cur_char;
            lexer_drop_char(lexer);
        } while(isdigit(lexer->cur_char));
        buf[len] = 0;
        return lexer->cur_tok = token_new(TOK_NUM, buf);
    }
    
    return lexer->cur_tok = token_new(TOK_INVALID, "");
}

Lexer lexer_new(const char *filepath)
{
    FILE *f;
    assert((f = fopen(filepath, "r")) != NULL && "Could not open file!");
    
    Lexer lexer = { .input = f };
    lexer.cur_char = getc(f);
    lexer_next_tok(&lexer);
    return lexer;
}

void lexer_free(Lexer lexer)
{
    fclose(lexer.input);
}

char* toktype_to_str(const TokenType type)
{
    switch(type)
    {
        case TOK_NUM: return "TOK_NUM";
        case TOK_ADD: return "TOK_ADD";
        case TOK_SUB: return "TOK_SUB";
        case TOK_MUL: return "TOK_MUL";
        case TOK_DIV: return "TOK_DIV";
        case TOK_MOD: return "TOK_MOD";
        case TOK_EXP: return "TOK_EXP";
        case TOK_NAME: return "TOK_NAME";
        case TOK_SIN: return "TOK_SIN";
        case TOK_COS: return "TOK_COS";
        case TOK_TAN: return "TOK_TAN";
        case TOK_ATAN: return "TOK_ATAN";
        case TOK_ASIN: return "TOK_ASIN";
        case TOK_ACOS: return "TOK_ACOS";
        case TOK_NEG: return "TOK_NEG";
        case TOK_EOF: return "TOK_EOF";
        case TOK_OPAREN: return "TOK_OPAREN";
        case TOK_CPAREN: return "TOK_CPAREN";
        case TOK_INVALID: return "TOK_INVALID";
        default: return "";
    }
    return "";
}

int get_precedence(const TokenType type)
{
    static const int precedences[TOK_EOF + 1] = {
        [TOK_ADD] = 4,
        [TOK_SUB] = 4,
        [TOK_MUL] = 3,
        [TOK_DIV] = 3,
        [TOK_MOD] = 3,
        [TOK_NEG] = 2,
        [TOK_EXP] = 1,
    };

    if(type < 0 || type > TOK_EOF) return false;

    return precedences[type];
}   

bool is_operator(const TokenType type)
{
   static const bool ops[TOK_EOF + 1] = {
       [TOK_ADD] = true,
       [TOK_SUB] = true,
       [TOK_MUL] = true,
       [TOK_DIV] = true,
       [TOK_MOD] = true,  
       [TOK_NEG] = true,
       [TOK_EXP] = true,
    };

    if(type < 0 || type > TOK_EOF) return false;
    
    return ops[type];
}

bool is_function(const TokenType type)
{
    static const bool is_function[TOK_EOF + 1] = {
        [TOK_SIN] = true,
        [TOK_COS] = true,
        [TOK_TAN] = true,
        [TOK_ASIN] = true,
        [TOK_ACOS] = true,
        [TOK_ATAN] = true,
    };

    if(type < 0 || type > TOK_EOF) return false;

    return is_function[type];
}

bool is_left_associative(const TokenType type)
{
    return type != TOK_NEG && type != TOK_EXP;
}

Token* pop_tok(void);
void push_tok(Token *tok);
Token* peek_tok(void);
bool is_empty(void);

void handle_operator(const Lexer *lexer)
{
    while(!is_empty() && is_operator(peek_tok()->type))
    {

        const int cur_p = get_precedence(lexer->cur_tok->type);
        const int peek_p = get_precedence(peek_tok()->type);

        if(peek_p < cur_p || (peek_p == cur_p && is_left_associative(lexer->cur_tok->type)))
        {
            printf("%s ", pop_tok()->lexeme);
        }
        else
        {
            break;
        }
    }
    push_tok(lexer->cur_tok);
}

void handle_closing_paren(void)
{
    while(!is_empty() && peek_tok()->type != TOK_OPAREN)
    {
        printf("%s ", pop_tok()->lexeme);
    }

    if(is_empty())
    {
        fprintf(stderr, "error: unmatched parenthesis!\n");
        exit(69);
    }

    pop_tok();

    if(!is_empty() && is_function(peek_tok()->type))
    {
        printf("%s ", pop_tok()->lexeme);
    }
}

void shunting_yard(Lexer *lexer)
{
    while(lexer->cur_tok->type != TOK_EOF)
    {
        if(lexer->cur_tok->type == TOK_NUM)
        {
            printf("%s ", lexer->cur_tok->lexeme);
        }
        else if(is_function(lexer->cur_tok->type) || lexer->cur_tok->type == TOK_OPAREN)
        {
            push_tok(lexer->cur_tok);
        }
        else if(is_operator(lexer->cur_tok->type))
        {    
            handle_operator(lexer);
        }
        else if(lexer->cur_tok->type == TOK_CPAREN)
        {
            handle_closing_paren();
        }
        lexer_next_tok(lexer);
    }
    
    while(!is_empty())
    {
        printf("%s ", pop_tok()->lexeme);
    }

    putchar('\n');
}

int main(int argc, char **argv)
{
    if(argc < 2)
    {
        fprintf(stderr, "error: USAGE: %s <filename>\n", argv[0]);
        return 1;
    }

    arena = arena_new(1024);
    Lexer lexer = lexer_new(argv[1]);
    shunting_yard(&lexer);
    // lexer_free(lexer);
    arena_free(arena);

    return 0;
}

#define MAXOP 1024
static Token *tok_stack[MAXOP];
static size_t tok_ptr;

Token* pop_tok(void)
{
    if(tok_ptr > 0) return tok_stack[--tok_ptr];
    fprintf(stderr, "error: token stack underflow!\n");
    exit(69);
}

void push_tok(Token *tok)
{
    if(tok_ptr < MAXOP) 
    {
        tok_stack[tok_ptr++] = tok;
    }
    else 
    {
        fprintf(stderr, "error: token stack overflow!\n");
        exit(69);
    }
}

Token* peek_tok(void)
{
    if(tok_ptr > 0) return tok_stack[tok_ptr - 1];
    fprintf(stderr, "error: token stack underflow!\n");
    exit(69);
}

bool is_empty(void)
{
    return tok_ptr == 0;
}
