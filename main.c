#include <ctype.h>
#include <endian.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#define MAX_IDENT 256

typedef enum {
  none = 0,
  ident,
  number,
  charCon,
  plus,
  minus,
  times,
  slash,
  rem,
  eql,
  neq,
  lss,
  leq,
  gtr,
  geq,
  and,
  or,
  assign,
  pplus,
  mminus,
  semicolon,
  comma,
  period,
  lpar,
  rpar,
  lbrack,
  rbrack,
  lbrace,
  rbrace,
  break_,
  class_,
  else_,
  final_,
  if_,
  new_,
  print_,
  program_,
  read_,
  return_,
  void_,
  while_,
  eof_
} lCode;

typedef struct {
  lCode kind;          /* код лексемы */
  int line;            /* строка лексемы */
  int col;             /* столбец лексемы */
  char val[MAX_IDENT]; /* значение лексемы */
  long long numVal;    /* числовое значение лексемы (number, charCon) */
} Token;

static FILE *in;      /* входной поток литер */
static char ch;       /* следующая необработанная литера */
static int line, col; /* строка и столбец ch */

static void nextCh() {
  ch = fgetc(in);
  col++;
  if (ch == '\n') {
    line++;
    col = 0;
  }
}

static void init(FILE *r) {
  in = r;
  line = 1, col = 0;
  nextCh();
}

lCode getKeyword(const char *s) {
    switch (s[0]) {
    case 'b':
        return strcmp(s, "break") == 0 ? break_ : none;
    case 'c':
        return strcmp(s, "class") == 0 ? class_ : none;
    case 'e':
        return strcmp(s, "else") == 0 ? else_ : none;
    case 'f':
        return strcmp(s, "final") == 0 ? final_ : none;
    case 'i':
        return strcmp(s, "if") == 0 ? if_ : none;
    case 'n':
        return strcmp(s, "new") == 0 ? new_ : none;
    case 'p':
        if (strcmp(s, "print") == 0)   return print_;
        if (strcmp(s, "program") == 0) return program_;
        break;
    case 'r':
        if (strcmp(s, "read") == 0)   return read_;
        if (strcmp(s, "return") == 0) return return_;
        break;
    case 'v':
        return strcmp(s, "void") == 0 ? void_ : none;
    case 'w':
        return strcmp(s, "while") == 0 ? while_ : none;
    }
    return none;
}


void readName(Token *t) {
  int idx = 0;

  while (isalnum(ch) || ch == '_') {
    if (idx >= MAX_IDENT - 1)
      break;
    t->val[idx] = ch;
    idx++;
    nextCh();
  }

  t->val[idx] = '\0';

  lCode keywordName = getKeyword(t->val);

  if (keywordName != none)
    t->kind = keywordName;
  else
    t->kind = ident;
}

void readNumber(Token *t) {
  long long value = 0;

  while (isdigit(ch)) {
    value = value * 10 + (ch - '0');
    nextCh();
    if (!isdigit(ch))
      errno = 1337;
  }
  t->numVal = value;
  t->kind = number;
}

void readCharCon(Token *t) {
  nextCh();
  if (isascii(ch)) {
    nextCh();
    if (ch != '\'')
      errno = 228;
    else
      t->numVal = (long long)ch;
  }

  t->kind = charCon;
}

static Token next() {
  while (isspace(ch))
    nextCh();

  Token t;
  t.line = line;
  t.col = col;

  /* идентификаторы и ключевые слова */
  if (isalpha(ch) || ch == '_') {
    readName(&t);
  } else if (isdigit(ch)) { /* числа */
    readNumber(&t);
  } else {
    switch (ch) {
    /* литерные константы */
    case '\'':
      readCharCon(&t);
      break;

    /* однолитерные лексемы */
    case ';':
      nextCh();
      t.kind = semicolon;
      break;
    case '.':
      nextCh();
      t.kind = period;
      break;
    case '*':
      nextCh();
      t.kind = times;
      break;
    case '%':
      nextCh();
      t.kind = rem;
      break;
    case ',':
      nextCh();
      t.kind = semicolon;
      break;
    case '(':
      nextCh();
      t.kind = lpar;
      break;
    case ')':
      nextCh();
      t.kind = rpar;
      break;
    case '[':
      nextCh();
      t.kind = lbrack;
      break;
    case ']':
      nextCh();
      t.kind = rbrack;
      break;
    case '{':
      nextCh();
      t.kind = lbrace;
      break;
    case '}':
      nextCh();
      t.kind = rbrace;
      break;
    case EOF:
      nextCh();
      t.kind = eof_;
      break;

    /* многолитерные лексемы */
    case '=':
      nextCh();
      if (ch == '=') {
        nextCh();
        t.kind = eql;
      } else
        t.kind = assign;
      break;
    case '&':
      nextCh();
      if (ch == '&') {
        nextCh();
        t.kind = and;
      } else
        t.kind = none;
      break;
    case '!':
      nextCh();
      if (ch == '=') {
        nextCh();
        t.kind = neq;
      } else
        t.kind = none;
      break;
    case '<':
      nextCh();
      if (ch == '=') {
        nextCh();
        t.kind = leq;
      } else
        t.kind = lss;
      break;
    case '>':
      nextCh();
      if (ch == '=') {
        nextCh();
        t.kind = geq;
      } else
        t.kind = gtr;
      break;
    case '|':
      nextCh();
      if (ch == '|') {
        nextCh();
        t.kind = or;
      } else
        t.kind = none;
      break;
    case '+':
      nextCh();
      if (ch == '+') {
        nextCh();
        t.kind = pplus;
      } else
        t.kind = plus;
      break;
    case '-':
      nextCh();
      if (ch == '-') {
        nextCh();
        t.kind = mminus;
      } else
        t.kind = minus;
      break;
    /* комментарий или оператор / */
    case '/':
      nextCh();
      if (ch == '/') {
        do
          nextCh();
        while (ch != '\n' && ch != EOF);
        t = next();
      } else if (ch == '*') {
        while (1) {
          nextCh();
          if (ch == '*') {
            nextCh();
            if (ch == '/')
              break;
          }
        }
        t = next();
      } else
        t.kind = slash;
      break;
    default:
      nextCh();
      t.kind = none;
      break;
    }
  }

  return t;
}

int main(void) {
  FILE *my_text = fopen("my_text.txt", "r");
  if (my_text == NULL) {
    printf("Cant open the stream file\n");
    return 1;
  }
  init(my_text);
  Token t = next();
  do {
    printf("%d -> ", t.kind);
    t = next();
  } while (t.kind != eof_);
  printf("\n");
  fclose(my_text);

  return 0;
}
