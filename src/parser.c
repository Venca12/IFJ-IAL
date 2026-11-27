/**
* @file parser.c
 * @brief Syntactic analysis of statements by recursive descent (expressions are handled by expr_parse)
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

#include "parser.h"
#include "ast.h"
#include "expr.h"

#include <stdlib.h>
#include <string.h>

bool at_word(Parser *p, char *word);
Token fetch(Parser *p);
void keep_token(Parser *p, Token t);
void release_tokens(Parser *p);
void parser_next(Parser *p);
bool accept(Parser *p, TokenType type);
bool expect(Parser *p, TokenType type);
bool at_line_end(Parser *p);
bool expect_line_end(Parser *p);
char *token_type_name(TokenType type);

AstNode *parse_program(Parser *p);
AstNode *parse_fn_def(Parser *p);
AstNode *parse_param(Parser *p);
AstNode *parse_type(Parser *p);
bool parse_paren_list(Parser *p, AstNode *(*parseItem)(Parser *p), AstList *out);
AstNode *parse_block(Parser *p);
AstNode *parse_stmt(Parser *p);
AstNode *parse_rhs(Parser *p);
AstNode *parse_var_def(Parser *p);
AstNode *parse_assign(Parser *p);
bool at_value_start(const Parser *p);
AstNode *parse_return(Parser *p);
AstNode *parse_call(Parser *p);
AstNode *parse_if(Parser *p, bool asValue);
AstNode *parse_while(Parser *p);

AstNode *parse_value(Parser *p);
AstNode *parse_line(Parser *p);
AstNode *parse_body(Parser *p);
AstNode *parse_for(Parser *p);
AstNode *parse_func_type(Parser *p);
AstNode *parse_lambda(Parser *p);
AstNode *parser_parse_lambda(Parser *p);

/** Prints a token for error messages: identifier name, literal value or token kind. */
void token_fprint(FILE *out, const Token *tok)
{
    switch (tok->type)
    {
    case TOKEN_IDENTIFIER:
        fputs(tok->value.text != NULL ? tok->value.text : "<ID bez jména>", out);
        break;
    case TOKEN_NUMBER_INT:
        fprintf(out, "%lld", tok->value.intValue);
        break;
    case TOKEN_NUMBER_DOUBLE:
        ast_print_double(out, tok->value.doubleValue);
        break;
    case TOKEN_STRING:
        ast_print_string(out, tok->value.text);
        break;
    default:
        fputs(token_type_name(tok->type), out);
        break;
    }
}


/** tok is an ID with the given text (ifj26, to, until, by are IDs, not keywords). */
bool at_word(Parser *p, char *word)
{
    return p->tok.type == TOKEN_IDENTIFIER && strcmp(p->tok.value.text, word) == 0;
}

/** Records a syntax error: only the first error code is kept, message goes to stderr. */
void parser_error(Parser *p, const int code, const char *msg)
{
    if (p->error == 0)
    {
        p->error = code;
        fprintf(stderr, "radek %u: chyba %i: %s ", p->tok.line, code, msg);
        token_fprint(stderr, &(p->tok));
        fprintf(stderr, "\n");
    }
}


/** Next token from the lexer; keeps its text for later, TOKEN_ERROR -> error 1. */
Token fetch(Parser *p)
{
    Token t = lexer_next_token(p->lexer);
    keep_token(p, t);
    if (t.type == TOKEN_ERROR && p->error == 0)
    {
        p->error = 1;
        fprintf(stderr, "radek %u: chyba 1: lexikalni chyba\n", t.line);
    }
    return t;
}

/** Stores ID and string tokens so their texts live until parsing ends. */
void keep_token(Parser *p, Token t)
{
    if (t.type != TOKEN_IDENTIFIER && t.type != TOKEN_STRING)
    {
        return;
    }
    if (p->ownedCount == p->ownedCap)
    {
        size_t newCap = p->ownedCap == 0 ? 64 : p->ownedCap * 2;
        Token *owned = realloc(p->owned, newCap * sizeof *owned);
        if (owned == NULL)
        {
            parser_error(p, 99, "dosla pamet");
            return;
        }
        p->owned = owned;
        p->ownedCap = newCap;
    }
    p->owned[p->ownedCount] = t;
    p->ownedCount++;
}

/** Frees the texts of all stored tokens. */
void release_tokens(Parser *p)
{
    for (size_t i = 0; i < p->ownedCount; i++)
    {
        token_free(&p->owned[i]);
    }
    free(p->owned);
    p->owned = NULL;
    p->ownedCount = 0;
    p->ownedCap = 0;
}

/** Shifts the token window: tok <- nextTok <- peek2 <- lexer. */
void parser_next(Parser *p)
{
    p->tok = p->nextTok;
    p->nextTok = p->peek2;
    p->peek2 = fetch(p);
}

/** Optional token: if tok has this type, consume it and return true. */
bool accept(Parser *p, TokenType type)
{
    if (p->tok.type == type)
    {
        parser_next(p);
        return true;
    }
    return false;
}

/** Required token: consume it, otherwise error 2. */
bool expect(Parser *p, TokenType type)
{
    if (p->tok.type != type)
    {
        char msg[64];
        snprintf(msg, sizeof msg, "ocekavano %s", token_type_name(type));
        parser_error(p, 2, msg);
        return false;
    }
    parser_next(p);
    return true;
}

/** tok is EOL, DEDENT or EOF. */
bool at_line_end(Parser *p)
{
    return p->tok.type == TOKEN_EOL || p->tok.type == TOKEN_DEDENT || p->tok.type == TOKEN_EOF;
}

/** End of line: EOL is consumed, DEDENT and EOF are only checked. */
bool expect_line_end(Parser *p)
{
    if (p->tok.type == TOKEN_DEDENT || p->tok.type == TOKEN_EOF)
    {
        return true;
    }
    return expect(p, TOKEN_EOL);
}

/** Entry point: parses the whole program into *out, returns 0 or the error code. */
int parser_parse(Lexer *lexer, AstNode **out)
{
    Parser p = {0};
    p.lexer = lexer;
    p.tok = fetch(&p);
    p.nextTok = fetch(&p);
    p.peek2 = fetch(&p);
    AstNode *program = parse_program(&p);
    release_tokens(&p);
    if (p.error != 0)
    {
        *out = NULL;
        return p.error;
    }
    if (program == NULL)
    {
        *out = NULL;
        return 99;
    }
    *out = program;
    return 0;
}

/** Token type -> text for error messages. */
char *token_type_name(TokenType type)
{
    switch (type)
    {
    case TOKEN_IDENTIFIER:
        return "ID";
    case TOKEN_KW_DEF:
        return "def";
    case TOKEN_KW_DO:
        return "do";
    case TOKEN_KW_DOUBLE:
        return "Double";
    case TOKEN_KW_ELSE:
        return "else";
    case TOKEN_KW_IF:
        return "if";
    case TOKEN_KW_IMPORT:
        return "import";
    case TOKEN_KW_INT:
        return "Int";
    case TOKEN_KW_RETURN:
        return "return";
    case TOKEN_KW_STRING:
        return "String";
    case TOKEN_KW_THEN:
        return "then";
    case TOKEN_KW_UNIT:
        return "Unit";
    case TOKEN_KW_VAL:
        return "val";
    case TOKEN_KW_VAR:
        return "var";
    case TOKEN_KW_WHILE:
        return "while";
    case TOKEN_NUMBER_INT:
        return "INT_LIT";
    case TOKEN_NUMBER_DOUBLE:
        return "DOUBLE_LIT";
    case TOKEN_STRING:
        return "STRING_LIT";
    case TOKEN_PLUS:
        return "+";
    case TOKEN_MINUS:
        return "-";
    case TOKEN_STAR:
        return "*";
    case TOKEN_DIVIDE:
        return "/";
    case TOKEN_EQUAL:
        return "==";
    case TOKEN_NOT_EQUAL:
        return "!=";
    case TOKEN_LESS:
        return "<";
    case TOKEN_LESS_EQUAL:
        return "<=";
    case TOKEN_GREATER:
        return ">";
    case TOKEN_GREATER_EQUAL:
        return ">=";
    case TOKEN_ASSIGN:
        return "=";
    case TOKEN_DOT:
        return ".";
    case TOKEN_COLON:
        return ":";
    case TOKEN_SEMICOLON:
        return ";";
    case TOKEN_COMMA:
        return ",";
    case TOKEN_LEFT_PAREN:
        return "(";
    case TOKEN_RIGHT_PAREN:
        return ")";
    case TOKEN_MAIN:
        return "@main";
    case TOKEN_EOL:
        return "EOL";
    case TOKEN_INDENT:
        return "INDENT";
    case TOKEN_DEDENT:
        return "DEDENT";
    case TOKEN_EOF:
        return "EOF";
    case TOKEN_ERROR:
        return "ERROR";
    case TOKEN_KW_BOOLEAN:
        return "Boolean";
    case TOKEN_KW_FOR:
        return "for";
    case TOKEN_KW_TRUE:
        return "true";
    case TOKEN_KW_FALSE:
        return "false";
    case TOKEN_NOT:
        return "!";
    case TOKEN_AND:
        return "&&";
    case TOKEN_OR:
        return "||";
    case TOKEN_LEFT_ARROW:
        return "<-";
    case TOKEN_ARROW:
        return "=>";
    case TOKEN_UNDERSCORE:
        return "_";
    }
    return "?";
}

/** Rules 1-5: import ifj26 . * EOL {fn_def} EOF */
AstNode *parse_program(Parser *p)
{
    const unsigned int line = p->tok.line;
    if (!expect(p, TOKEN_KW_IMPORT))
    {
        return NULL;
    }
    if (p->tok.type != TOKEN_IDENTIFIER || strcmp(p->tok.value.text, "ifj26") != 0)
    {
        parser_error(p, 2, "prolog musi byt import ifj26.*");
        return NULL;
    }
    parser_next(p);
    if (!expect(p, TOKEN_DOT) || !expect(p, TOKEN_STAR) || !expect_line_end(p))
    {
        return NULL;
    }
    AstNode *program = ast_program(line);
    while (p->tok.type != TOKEN_EOF)
    {
        AstNode *fn = parse_fn_def(p);
        if (fn == NULL)
        {
            return NULL;
        }
        ast_list_push(&program->program.fns, fn);
    }
    return program;
}

/** Rules 6-16: [@main [EOL]] def ID (params) [: type] = (EOL block | value [EOL]) */
AstNode *parse_fn_def(Parser *p)
{
    unsigned int line = p->tok.line;
    bool isMain = accept(p, TOKEN_MAIN);
    if (isMain == true)
    {
        accept(p, TOKEN_EOL);
    }
    if (!expect(p, TOKEN_KW_DEF))
    {
        return NULL;
    }
    Token name = p->tok;
    if (!expect(p, TOKEN_IDENTIFIER))
    {
        return NULL;
    }

    AstNode *fn = ast_fn_def(name.value.text, isMain, line);
    if (!parse_paren_list(p, parse_param, &fn->fnDef.params))
    {
        return NULL;
    }
    if (accept(p, TOKEN_COLON))
    {
        fn->fnDef.retType = parse_type(p);
        if (fn->fnDef.retType == NULL)
        {
            return NULL;
        }
    }
    if (!expect(p, TOKEN_ASSIGN))
    {
        return NULL;
    }
    if (accept(p, TOKEN_EOL) == true)
    {
        fn->fnDef.body = parse_block(p);
        if (fn->fnDef.body == NULL)
        {
            return NULL;
        }
    }
    else
    {
        fn->fnDef.body = parse_value(p);
        if (fn->fnDef.body == NULL)
        {
            return NULL;
        }
        if (!ast_ends_with_block(fn->fnDef.body) && !expect_line_end(p))
        {
            return NULL;
        }
    }
    return fn;
}

/** Rule 17: ID : type */
AstNode *parse_param(Parser *p)
{
    Token name = p->tok;
    if (!expect(p, TOKEN_IDENTIFIER) || !expect(p, TOKEN_COLON))
    {
        return NULL;
    }
    AstNode *type = parse_type(p);
    if (type == NULL)
    {
        return NULL;
    }
    return ast_param(name.value.text, type, name.line);
}

/** Rules 18-23: Int | Double | String | Unit | Boolean | func_type */
AstNode *parse_type(Parser *p)
{
    int line = p->tok.line;
    DataType typ = 0;
    switch (p->tok.type)
    {
    case TOKEN_KW_INT:
        typ = TYPE_INT;
        break;
    case TOKEN_KW_DOUBLE:
        typ = TYPE_DOUBLE;
        break;
    case TOKEN_KW_STRING:
        typ = TYPE_STRING;
        break;
    case TOKEN_KW_UNIT:
        typ = TYPE_UNIT;
        break;
    case TOKEN_KW_BOOLEAN:
        typ = TYPE_BOOLEAN;
        break;
    case TOKEN_LEFT_PAREN:
        return parse_func_type(p);
        break;
    default:
        parser_error(p, 2, "ocekavan typ");
        return NULL;
        break;
    }
    parser_next(p);
    return ast_type(typ, line);
}

/** Rules 24-33, 100-104: ( [item {, item} [,]] ), trailing comma only before ) on a new line. */
bool parse_paren_list(Parser *p, AstNode *(*parseItem)(Parser *p), AstList *out)
{
    if (!expect(p, TOKEN_LEFT_PAREN))
    {
        return false;
    }
    while (p->tok.type != TOKEN_RIGHT_PAREN)
    {
        AstNode *item = parseItem(p);
        if (item == NULL)
        {
            return false;
        }
        ast_list_push(out, item);
        unsigned int commaLine = p->tok.line;
        if (accept(p, TOKEN_COMMA) == false)
        {
            break;
        }
        if (p->tok.type == TOKEN_RIGHT_PAREN && p->tok.line == commaLine)
        {
            parser_error(p, 2, "koncova carka jen pred ')' na novem radku");
            return false;
        }
    }
    return expect(p, TOKEN_RIGHT_PAREN);
}

/** Rules 34-36: INDENT stmt {stmt} DEDENT */
AstNode *parse_block(Parser *p)
{
    int line = p->tok.line;
    if (!expect(p, TOKEN_INDENT))
    {
        return NULL;
    }
    AstNode *block = ast_block(line);
    do
    {
        AstNode *stmt = parse_stmt(p);
        if (stmt == NULL)
        {
            return NULL;
        }
        ast_list_push(&block->block.stmts, stmt);
    } while (p->tok.type != TOKEN_DEDENT);
    if (!expect(p, TOKEN_DEDENT))
    {
        return NULL;
    }
    return block;
}

/** Rules 37-42: line (EOL | ; [EOL] | nothing after a block); a line must not start with an operator. */
AstNode *parse_stmt(Parser *p)
{
    if (p->tok.type == TOKEN_MINUS || p->tok.type == TOKEN_PLUS || p->tok.type == TOKEN_STAR ||
        p->tok.type == TOKEN_DIVIDE || p->tok.type == TOKEN_LESS || p->tok.type == TOKEN_LESS_EQUAL ||
        p->tok.type == TOKEN_GREATER || p->tok.type == TOKEN_GREATER_EQUAL || p->tok.type == TOKEN_EQUAL ||
        p->tok.type == TOKEN_NOT_EQUAL || p->tok.type == TOKEN_AND || p->tok.type == TOKEN_OR)
    {
        parser_error(p, 2, "radek nesmi zacinat operatorem");
        return NULL;
    }
    AstNode *stmt = parse_line(p);
    if (stmt == NULL)
    {
        return NULL;
    }
    if (ast_ends_with_block(stmt))
    {
        return stmt;
    }
    if (accept(p, TOKEN_SEMICOLON) && p->tok.type != TOKEN_EOL)
    {
        return stmt;
    }
    if (!expect_line_end(p))
    {
        return NULL;
    }
    return stmt;
}

/** Rules 43-44: EOL block | value */
AstNode *parse_rhs(Parser *p)
{
    if (accept(p, TOKEN_EOL))
    {
        return parse_block(p);
    }
    return parse_value(p);
}

/** Rules 45-49: (val | var) ID [: type] = rhs */
AstNode *parse_var_def(Parser *p)
{
    int line = p->tok.line;
    bool isVar = (p->tok.type == TOKEN_KW_VAR);
    parser_next(p);
    Token name = p->tok;
    if (!expect(p, TOKEN_IDENTIFIER))
    {
        return NULL;
    }
    AstNode *type = NULL;
    if (accept(p, TOKEN_COLON) == true)
    {
        type = parse_type(p);
        if (type == NULL)
        {
            return NULL;
        }
    }
    if (!expect(p, TOKEN_ASSIGN))
    {
        return NULL;
    }
    AstNode *init = parse_rhs(p);
    if (init == NULL)
    {
        return NULL;
    }
    return ast_var_def(name.value.text, isVar, type, init, line);
}

/** Rule 50: ID = rhs */
AstNode *parse_assign(Parser *p)
{
    Token name = p->tok;
    if (!expect(p, TOKEN_IDENTIFIER) || !expect(p, TOKEN_ASSIGN))
    {
        return NULL;
    }
    AstNode *value = parse_rhs(p);
    if (value == NULL)
    {
        return NULL;
    }
    return ast_assign(name.value.text, value, name.line);
}

/** tok can start a value (FIRST(value)). */
bool at_value_start(const Parser *p)
{
    switch (p->tok.type)
    {
    case TOKEN_KW_IF:
    case TOKEN_LEFT_PAREN:
    case TOKEN_IDENTIFIER:
    case TOKEN_NUMBER_INT:
    case TOKEN_NUMBER_DOUBLE:
    case TOKEN_STRING:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
    case TOKEN_NOT:
    case TOKEN_MINUS:
        return true;
    default:
        return false;
    }
}

/** Rules 51-53: return [value] */
AstNode *parse_return(Parser *p)
{
    int line = p->tok.line;
    if (!expect(p, TOKEN_KW_RETURN))
    {
        return NULL;
    }
    if (!at_value_start(p))
    {
        return ast_return(NULL, line);
    }
    AstNode *value = parse_value(p);
    if (value == NULL)
    {
        return NULL;
    }
    return ast_return(value, line);
}

/** Rules 99-104: ID ( [value {, value}] ) */
AstNode *parse_call(Parser *p)
{
    Token name = p->tok;
    if (!expect(p, TOKEN_IDENTIFIER))
    {
        return NULL;
    }
    AstNode *call = ast_call(name.value.text, name.line);
    if (parse_paren_list(p, parse_value, &call->call.args) == false)
    {
        return NULL;
    }
    return call;
}

/** Rules 54-63: if expr then body [[EOL] else (if | body)], asValue = else is required. */
AstNode *parse_if(Parser *p, bool asValue)
{
    int line = p->tok.line;
    if (!expect(p, TOKEN_KW_IF))
    {
        return NULL;
    }
    AstNode *cond = expr_parse(p);
    if (cond == NULL || !expect(p, TOKEN_KW_THEN))
    {
        return NULL;
    }
    AstNode *thenBranch = parse_body(p);
    if (thenBranch == NULL)
    {
        return NULL;
    }
    if (p->tok.type == TOKEN_EOL && p->nextTok.type == TOKEN_KW_ELSE)
    {
        parser_next(p);
    }
    AstNode *elseBranch = NULL;
    if (accept(p, TOKEN_KW_ELSE))
    {
        if (p->tok.type == TOKEN_KW_IF)
        {
            elseBranch = parse_if(p, asValue);
        }
        else
        {
            elseBranch = parse_body(p);
        }
        if (elseBranch == NULL)
        {
            return NULL;
        }
    }
    else if (asValue)
    {
        parser_error(p, 2, "if jako vyraz musi mit else");
        return NULL;
    }
    return ast_if(cond, thenBranch, elseBranch, line);
}

/** Rule 64: while expr do EOL block */
AstNode *parse_while(Parser *p)
{
    int line = p->tok.line;
    if (!expect(p, TOKEN_KW_WHILE))
    {
        return NULL;
    }
    AstNode *cond = expr_parse(p);
    if (cond == NULL || !expect(p, TOKEN_KW_DO))
    {
        return NULL;
    }
    if (!expect(p, TOKEN_EOL))
    {
        return NULL;
    }
    AstNode *body = parse_block(p);
    if (body == NULL)
    {
        return NULL;
    }
    return ast_while(cond, body, line);
}

/** Rules 65-68, 98: if | lambda | ( ) | expr */
AstNode* parse_value(Parser *p)
{
    if (p->tok.type == TOKEN_KW_IF)
    {
        return parse_if(p, true);
    }
    if (parser_at_lambda(p))
    {
        return parse_lambda(p);
    }
    if (p->tok.type == TOKEN_LEFT_PAREN && p->nextTok.type == TOKEN_RIGHT_PAREN)
    {
        AstNode *unit = ast_unit_lit(p->tok.line);
        parser_next(p); // (
        parser_next(p); // )
        return unit;
    }
    return expr_parse(p);
}

/** For expr_parse: function call as an operand (FUNEXP). */
AstNode *parser_parse_call(Parser *p)
{
    return parse_call(p);
}

/** Rules 69-79: ID = -> assign, keyword -> its statement, otherwise value. */
AstNode *parse_line(Parser *p)
{
    Token t = p->tok;
    if (t.type == TOKEN_IDENTIFIER && p->nextTok.type == TOKEN_ASSIGN)
    {
        return parse_assign(p);
    }
    switch (t.type)
    {
    case TOKEN_KW_IF:
        return parse_if(p, false);
    case TOKEN_KW_WHILE:
        return parse_while(p);
    case TOKEN_KW_FOR:
        return parse_for(p);
    case TOKEN_KW_VAL:
    case TOKEN_KW_VAR:
        return parse_var_def(p);
    case TOKEN_KW_RETURN:
        return parse_return(p);
    default:
        return parse_value(p);
    }
}

/** Rules 80-81: EOL block | one-line statement (not val/var). */
AstNode *parse_body(Parser *p)
{
    if (accept(p, TOKEN_EOL))
    {
        return parse_block(p);
    }
    if (p->tok.type == TOKEN_KW_VAL || p->tok.type == TOKEN_KW_VAR)
    {
        parser_error(p, 2, "definice nemuze byt jednoradkove telo");
        return NULL;
    }
    return parse_line(p);
}

/** For expr_parse: if as an operand (CONTROL). */
AstNode *parser_parse_if(Parser *p)
{
    return parse_if(p, true);
}

/** Rules 82-93: for (gen {if expr} | EOL INDENT gen EOL {if expr EOL} DEDENT) do body,
 *        gen = ID <- expr (to | until) expr [by expr] */
AstNode *parse_for(Parser *p)
{
    unsigned int line = p->tok.line;
    if (!expect(p, TOKEN_KW_FOR))
    {
        return NULL;
    }
    bool multiline = accept(p, TOKEN_EOL);
    if (multiline)
    {
        if (!expect(p, TOKEN_INDENT))
        {
            return NULL;
        }
    }
    Token name = p->tok;
    if (!expect(p, TOKEN_IDENTIFIER))
    {
        return NULL;
    }
    AstNode *loop = ast_for(name.value.text, line);
    if (!expect(p, TOKEN_LEFT_ARROW))
    {
        return NULL;
    }
    loop->forStmt.from = expr_parse(p);
    if (loop->forStmt.from == NULL)
    {
        return NULL;
    }
    if (at_word(p, "to"))
    {
        loop->forStmt.inclusive = true;
    }
    else if (at_word(p, "until"))
    {
        loop->forStmt.inclusive = false;
    }
    else
    {
        parser_error(p, 2, "ocekavano to nebo until");
        return NULL;
    }
    parser_next(p);
    loop->forStmt.to = expr_parse(p);
    if (loop->forStmt.to == NULL)
    {
        return NULL;
    }
    if (at_word(p, "by"))
    {
        parser_next(p);
        loop->forStmt.step = expr_parse(p);
        if (loop->forStmt.step == NULL)
        {
            return NULL;
        }
    }
    if (multiline == true)
    {
        if (!expect(p, TOKEN_EOL))
        {
            return NULL;
        }
    }
    while (accept(p, TOKEN_KW_IF))
    {
        AstNode *guard = expr_parse(p);
        if (guard == NULL)
        {
            return NULL;
        }
        ast_list_push(&loop->forStmt.guards, guard);
        if (multiline)
        {
            if (!expect(p, TOKEN_EOL))
            {
                return NULL;
            }
        }
    }
    if (multiline)
    {
        if (!expect(p, TOKEN_DEDENT))
        {
            return NULL;
        }
    }
    if (!expect(p, TOKEN_KW_DO))
    {
        return NULL;
    }
    loop->forStmt.body = parse_body(p);
    if (loop->forStmt.body == NULL)
    {
        return NULL;
    }
    return loop;
}

/** Rule 94: ( [type {, type}] ) => type */
AstNode *parse_func_type(Parser *p)
{
    AstNode *type = ast_type(TYPE_FUNC, p->tok.line);
    if (!parse_paren_list(p, parse_type, &type->type.params))
    {
        return NULL;
    }
    if (!expect(p, TOKEN_ARROW))
    {
        return NULL;
    }
    type->type.ret = parse_type(p);
    if (type->type.ret == NULL)
    {
        return NULL;
    }
    return type;
}

/** tok starts a lambda: ( ID : or ( ) => (needs peek2). */
bool parser_at_lambda(const Parser *p)
{
    return p->tok.type == TOKEN_LEFT_PAREN && ((p->nextTok.type == TOKEN_IDENTIFIER && p->peek2.type == TOKEN_COLON) ||
                                               (p->nextTok.type == TOKEN_RIGHT_PAREN && p->peek2.type == TOKEN_ARROW));
}

/** Rules 95-97: ( params ) => (EOL block | value) */
AstNode *parse_lambda(Parser *p)
{
    AstNode *lambda = ast_lambda(p->tok.line);
    if (!parse_paren_list(p, parse_param, &lambda->lambda.params))
    {
        return NULL;
    }
    if (!expect(p, TOKEN_ARROW))
    {
        return NULL;
    }
    if (accept(p, TOKEN_EOL))
    {
        lambda->lambda.body = parse_block(p);
    }
    else
    {
        lambda->lambda.body = parse_value(p);
    }

    if (lambda->lambda.body == NULL)
    {
        return NULL;
    }
    return lambda;
}

/** For expr_parse: lambda as an operand (LAMBDAS). */
AstNode *parser_parse_lambda(Parser *p)
{
    return parse_lambda(p);
}