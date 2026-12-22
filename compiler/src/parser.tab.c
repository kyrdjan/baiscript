/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 8 "src/parser.y"

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "bai.h"

int real_yylex(void);
int yylex(void);
void yyerror(const char *s);
extern int yylineno;
void lexer_begin(const char *src);
void lexer_end(void);

static int syntax_errors = 0;
static Node *mk_bin(int op, Node *l, Node *r, int line, int col) {
  Node *n = node_new(N_BINOP, line, col);
  n->op = op; n->a = l; n->b = r;
  return n;
}
static Node *mk_var(char *name, int line, int col) {
  Node *n = node_new(N_VAR, line, col);
  n->name = name;
  return n;
}

#line 97 "src/parser.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "parser.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_ENTEGER = 3,                    /* "ENTEGER"  */
  YYSYMBOL_PRENT = 4,                      /* "PRENT"  */
  YYSYMBOL_KUNG = 5,                       /* "KUNG"  */
  YYSYMBOL_KUNDILI = 6,                    /* "KUNDILI"  */
  YYSYMBOL_SAMTANG = 7,                    /* "SAMTANG"  */
  YYSYMBOL_UG = 8,                         /* "UG"  */
  YYSYMBOL_OR = 9,                         /* "OR"  */
  YYSYMBOL_DILI = 10,                      /* "DILI"  */
  YYSYMBOL_IDENT = 11,                     /* "identifier"  */
  YYSYMBOL_INT = 12,                       /* "integer literal"  */
  YYSYMBOL_STRING = 13,                    /* "string literal"  */
  YYSYMBOL_INC = 14,                       /* "'++'"  */
  YYSYMBOL_DEC = 15,                       /* "'--'"  */
  YYSYMBOL_ADD_ASSIGN = 16,                /* "'+='"  */
  YYSYMBOL_SUB_ASSIGN = 17,                /* "'-='"  */
  YYSYMBOL_MUL_ASSIGN = 18,                /* "'*='"  */
  YYSYMBOL_DIV_ASSIGN = 19,                /* "'/='"  */
  YYSYMBOL_MOD_ASSIGN = 20,                /* "'%='"  */
  YYSYMBOL_EQ = 21,                        /* "'=='"  */
  YYSYMBOL_NE = 22,                        /* "'!='"  */
  YYSYMBOL_LE = 23,                        /* "'<='"  */
  YYSYMBOL_GE = 24,                        /* "'>='"  */
  YYSYMBOL_25_ = 25,                       /* '('  */
  YYSYMBOL_26_ = 26,                       /* ')'  */
  YYSYMBOL_27_ = 27,                       /* '!'  */
  YYSYMBOL_28_ = 28,                       /* '{'  */
  YYSYMBOL_29_ = 29,                       /* '}'  */
  YYSYMBOL_30_ = 30,                       /* ','  */
  YYSYMBOL_31_ = 31,                       /* '='  */
  YYSYMBOL_32_ = 32,                       /* '<'  */
  YYSYMBOL_33_ = 33,                       /* '>'  */
  YYSYMBOL_34_ = 34,                       /* '+'  */
  YYSYMBOL_35_ = 35,                       /* '-'  */
  YYSYMBOL_36_ = 36,                       /* '*'  */
  YYSYMBOL_37_ = 37,                       /* '/'  */
  YYSYMBOL_38_ = 38,                       /* '%'  */
  YYSYMBOL_YYACCEPT = 39,                  /* $accept  */
  YYSYMBOL_program = 40,                   /* program  */
  YYSYMBOL_statement_list = 41,            /* statement_list  */
  YYSYMBOL_statement = 42,                 /* statement  */
  YYSYMBOL_matched = 43,                   /* matched  */
  YYSYMBOL_unmatched = 44,                 /* unmatched  */
  YYSYMBOL_simple_statement = 45,          /* simple_statement  */
  YYSYMBOL_block = 46,                     /* block  */
  YYSYMBOL_declaration = 47,               /* declaration  */
  YYSYMBOL_declarator_list = 48,           /* declarator_list  */
  YYSYMBOL_declarator = 49,                /* declarator  */
  YYSYMBOL_printing = 50,                  /* printing  */
  YYSYMBOL_print_list = 51,                /* print_list  */
  YYSYMBOL_print_item = 52,                /* print_item  */
  YYSYMBOL_expression = 53,                /* expression  */
  YYSYMBOL_assign_expr = 54,               /* assign_expr  */
  YYSYMBOL_assign_op = 55,                 /* assign_op  */
  YYSYMBOL_or_expr = 56,                   /* or_expr  */
  YYSYMBOL_and_expr = 57,                  /* and_expr  */
  YYSYMBOL_eq_expr = 58,                   /* eq_expr  */
  YYSYMBOL_rel_expr = 59,                  /* rel_expr  */
  YYSYMBOL_add_expr = 60,                  /* add_expr  */
  YYSYMBOL_mul_expr = 61,                  /* mul_expr  */
  YYSYMBOL_unary_expr = 62,                /* unary_expr  */
  YYSYMBOL_primary = 63                    /* primary  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  3
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   178

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  39
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  25
/* YYNRULES -- Number of rules.  */
#define YYNRULES  70
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  114

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   279


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    27,     2,     2,     2,    38,     2,     2,
      25,    26,    36,    34,    30,    35,     2,    37,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
      32,    31,    33,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    28,     2,    29,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_uint8 yyrline[] =
{
       0,    63,    63,    67,    68,    72,    73,    77,    79,    80,
      84,    85,    87,    92,    93,    94,    95,    96,    97,   101,
     105,   109,   110,   114,   115,   119,   120,   124,   125,   129,
     130,   134,   135,   139,   140,   144,   145,   146,   147,   148,
     149,   153,   154,   158,   159,   163,   164,   165,   169,   170,
     171,   172,   173,   177,   178,   179,   183,   184,   185,   186,
     190,   191,   192,   193,   194,   195,   197,   198,   202,   203,
     204
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  static const char *const yy_sname[] =
  {
  "end of file", "error", "invalid token", "ENTEGER", "PRENT", "KUNG",
  "KUNDILI", "SAMTANG", "UG", "OR", "DILI", "identifier",
  "integer literal", "string literal", "'++'", "'--'", "'+='", "'-='",
  "'*='", "'/='", "'%='", "'=='", "'!='", "'<='", "'>='", "'('", "')'",
  "'!'", "'{'", "'}'", "','", "'='", "'<'", "'>'", "'+'", "'-'", "'*'",
  "'/'", "'%'", "$accept", "program", "statement_list", "statement",
  "matched", "unmatched", "simple_statement", "block", "declaration",
  "declarator_list", "declarator", "printing", "print_list", "print_item",
  "expression", "assign_expr", "assign_op", "or_expr", "and_expr",
  "eq_expr", "rel_expr", "add_expr", "mul_expr", "unary_expr", "primary", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-99)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-3)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     -99,    24,    11,   -99,   -10,    43,    93,    33,    36,   119,
     147,   -99,    54,    57,   125,   -99,   -99,   119,   119,   -99,
     -99,   -99,   -99,   -99,    48,    51,     7,   -99,    76,    81,
      20,    -4,    38,    46,   -99,   -99,   -99,    62,    65,   -99,
     -99,    66,   -99,   -99,   125,   125,    34,   -99,   -99,   -99,
     -99,   -99,   -99,   -99,   -99,   -99,   125,   -99,   -99,     1,
      52,   -99,   -99,   -99,   -99,   -99,   125,   119,   119,   119,
     119,   119,   119,   119,   119,   119,   119,   119,   119,   119,
     125,    43,    93,    14,    17,   -99,   -99,   -99,   -99,    81,
      20,    -4,    -4,    38,    38,    38,    38,    46,    46,   -99,
     -99,   -99,   -99,   -99,   -99,    87,    87,   -99,    94,   -99,
     -99,    87,   -99,   -99
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       4,     0,     0,     1,     0,     0,    26,     0,     0,     0,
      68,    69,     0,     0,     0,    17,     4,     0,     0,     3,
       5,     6,     9,    16,     0,     0,     0,    32,    33,    42,
      44,    47,    52,    55,    59,    60,    18,    23,    20,    22,
      29,    25,    28,    30,     0,     0,    68,    67,    61,    62,
      36,    37,    38,    39,    40,    35,     0,    63,    64,     0,
       0,    66,    65,    13,    15,    14,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    34,    70,    19,    31,    41,
      43,    45,    46,    50,    51,    48,    49,    53,    54,    56,
      57,    58,    24,    21,    27,     0,     0,    10,     5,     8,
      12,     0,     7,    11
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -99,   -99,    97,     4,   -98,   -76,   -99,   -99,   -99,   -99,
      39,   -99,   -99,    37,   -12,    -6,   -99,   -99,    49,    55,
     -18,   -68,    35,    -8,   -99
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
       0,     1,     2,    19,    20,    21,    22,    23,    24,    38,
      39,    25,    41,    42,    26,    27,    56,    28,    29,    30,
      31,    32,    33,    34,    35
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int8 yytable[] =
{
      43,    47,    59,    93,    94,    95,    96,   108,   109,    61,
      62,    -2,     4,   112,     5,     6,     7,    36,     8,    71,
      72,     9,    10,    11,     3,    12,    13,    86,    73,    74,
     110,    66,    83,    84,    65,   113,    14,    66,    15,    16,
     105,    69,    70,   106,    66,    17,    18,    66,    48,    49,
      85,    91,    92,     4,    37,     5,     6,     7,    44,     8,
      88,    45,     9,    10,    11,    57,    12,    13,    58,    99,
     100,   101,    75,    76,   102,    63,    43,    14,    64,    15,
      16,    87,    77,    78,    79,    67,    17,    18,     4,    68,
       5,     6,     7,    80,     8,    81,    82,     9,    10,    11,
     111,    12,    13,     9,    10,    11,    40,    12,    13,   107,
      97,    98,    14,    60,    15,    16,    89,     0,    14,   104,
     103,    17,    18,    90,     0,     0,     0,    17,    18,     9,
      46,    11,     0,    12,    13,     9,    10,    11,     0,    12,
      13,     0,     0,     0,    14,     0,     0,     0,     0,     0,
      14,     0,     0,    17,    18,     0,     0,     0,     0,    17,
      18,    48,    49,    50,    51,    52,    53,    54,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    55
};

static const yytype_int8 yycheck[] =
{
       6,     9,    14,    71,    72,    73,    74,   105,   106,    17,
      18,     0,     1,   111,     3,     4,     5,    27,     7,    23,
      24,    10,    11,    12,     0,    14,    15,    26,    32,    33,
     106,    30,    44,    45,    27,   111,    25,    30,    27,    28,
      26,    21,    22,    26,    30,    34,    35,    30,    14,    15,
      56,    69,    70,     1,    11,     3,     4,     5,    25,     7,
      66,    25,    10,    11,    12,    11,    14,    15,    11,    77,
      78,    79,    34,    35,    80,    27,    82,    25,    27,    27,
      28,    29,    36,    37,    38,     9,    34,    35,     1,     8,
       3,     4,     5,    31,     7,    30,    30,    10,    11,    12,
       6,    14,    15,    10,    11,    12,    13,    14,    15,   105,
      75,    76,    25,    16,    27,    28,    67,    -1,    25,    82,
      81,    34,    35,    68,    -1,    -1,    -1,    34,    35,    10,
      11,    12,    -1,    14,    15,    10,    11,    12,    -1,    14,
      15,    -1,    -1,    -1,    25,    -1,    -1,    -1,    -1,    -1,
      25,    -1,    -1,    34,    35,    -1,    -1,    -1,    -1,    34,
      35,    14,    15,    16,    17,    18,    19,    20,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    31
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    40,    41,     0,     1,     3,     4,     5,     7,    10,
      11,    12,    14,    15,    25,    27,    28,    34,    35,    42,
      43,    44,    45,    46,    47,    50,    53,    54,    56,    57,
      58,    59,    60,    61,    62,    63,    27,    11,    48,    49,
      13,    51,    52,    54,    25,    25,    11,    62,    14,    15,
      16,    17,    18,    19,    20,    31,    55,    11,    11,    53,
      41,    62,    62,    27,    27,    27,    30,     9,     8,    21,
      22,    23,    24,    32,    33,    34,    35,    36,    37,    38,
      31,    30,    30,    53,    53,    54,    26,    29,    54,    57,
      58,    59,    59,    60,    60,    60,    60,    61,    61,    62,
      62,    62,    54,    49,    52,    26,    26,    42,    43,    43,
      44,     6,    43,    44
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    39,    40,    41,    41,    42,    42,    43,    43,    43,
      44,    44,    44,    45,    45,    45,    45,    45,    45,    46,
      47,    48,    48,    49,    49,    50,    50,    51,    51,    52,
      52,    53,    53,    54,    54,    55,    55,    55,    55,    55,
      55,    56,    56,    57,    57,    58,    58,    58,    59,    59,
      59,    59,    59,    60,    60,    60,    61,    61,    61,    61,
      62,    62,    62,    62,    62,    62,    62,    62,    63,    63,
      63
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     2,     0,     1,     1,     7,     5,     1,
       5,     7,     5,     2,     2,     2,     1,     1,     2,     3,
       2,     3,     1,     1,     3,     2,     1,     3,     1,     1,
       1,     3,     1,     1,     3,     1,     1,     1,     1,     1,
       1,     3,     1,     3,     1,     3,     3,     1,     3,     3,
       3,     3,     1,     3,     3,     1,     3,     3,     3,     1,
       1,     2,     2,     2,     2,     2,     2,     2,     1,     1,
       3
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)


/* YYLOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YYLOCATION_PRINT

#  if defined YY_LOCATION_PRINT

   /* Temporary convenience wrapper in case some people defined the
      undocumented and private YY_LOCATION_PRINT macros.  */
#   define YYLOCATION_PRINT(File, Loc)  YY_LOCATION_PRINT(File, *(Loc))

#  elif defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
}

#   define YYLOCATION_PRINT  yy_location_print_

    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT(File, Loc)  YYLOCATION_PRINT(File, &(Loc))

#  else

#   define YYLOCATION_PRINT(File, Loc) ((void) 0)
    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT  YYLOCATION_PRINT

#  endif
# endif /* !defined YYLOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (yylocationp);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YYLOCATION_PRINT (yyo, yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]));
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
  YYLTYPE *yylloc;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




/* The kind of the lookahead of this context.  */
static yysymbol_kind_t
yypcontext_token (const yypcontext_t *yyctx) YY_ATTRIBUTE_UNUSED;

static yysymbol_kind_t
yypcontext_token (const yypcontext_t *yyctx)
{
  return yyctx->yytoken;
}

/* The location of the lookahead of this context.  */
static YYLTYPE *
yypcontext_location (const yypcontext_t *yyctx) YY_ATTRIBUTE_UNUSED;

static YYLTYPE *
yypcontext_location (const yypcontext_t *yyctx)
{
  return yyctx->yylloc;
}

/* User defined function to report a syntax error.  */
static int
yyreport_syntax_error (const yypcontext_t *yyctx);

/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp)
{
  YY_USE (yyvaluep);
  YY_USE (yylocationp);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Location data for the lookahead symbol.  */
YYLTYPE yylloc
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  yylsp[0] = yylloc;
  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      yyerror_range[1] = yylloc;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END
  *++yylsp = yylloc;

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* program: statement_list  */
#line 63 "src/parser.y"
                                        { (yyvsp[0].node)->kind = N_PROGRAM; (yyvsp[0].node)->line = 1; g_ast = (yyvsp[0].node); (yyval.node) = (yyvsp[0].node); }
#line 1419 "src/parser.tab.c"
    break;

  case 3: /* statement_list: statement_list statement  */
#line 67 "src/parser.y"
                                        { node_add((yyvsp[-1].node), (yyvsp[0].node)); (yyval.node) = (yyvsp[-1].node); }
#line 1425 "src/parser.tab.c"
    break;

  case 4: /* statement_list: %empty  */
#line 68 "src/parser.y"
                                        { (yyval.node) = node_new(N_BLOCK, yylineno, 0); }
#line 1431 "src/parser.tab.c"
    break;

  case 5: /* statement: matched  */
#line 72 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1437 "src/parser.tab.c"
    break;

  case 6: /* statement: unmatched  */
#line 73 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1443 "src/parser.tab.c"
    break;

  case 7: /* matched: "KUNG" '(' expression ')' matched "KUNDILI" matched  */
#line 78 "src/parser.y"
                                        { (yyval.node) = node_new(N_IF, (yylsp[-6]).first_line, (yylsp[-6]).first_column); (yyval.node)->a = (yyvsp[-4].node); (yyval.node)->b = (yyvsp[-2].node); (yyval.node)->c = (yyvsp[0].node); }
#line 1449 "src/parser.tab.c"
    break;

  case 8: /* matched: "SAMTANG" '(' expression ')' matched  */
#line 79 "src/parser.y"
                                        { (yyval.node) = node_new(N_WHILE, (yylsp[-4]).first_line, (yylsp[-4]).first_column); (yyval.node)->a = (yyvsp[-2].node); (yyval.node)->b = (yyvsp[0].node); }
#line 1455 "src/parser.tab.c"
    break;

  case 9: /* matched: simple_statement  */
#line 80 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1461 "src/parser.tab.c"
    break;

  case 10: /* unmatched: "KUNG" '(' expression ')' statement  */
#line 84 "src/parser.y"
                                        { (yyval.node) = node_new(N_IF, (yylsp[-4]).first_line, (yylsp[-4]).first_column); (yyval.node)->a = (yyvsp[-2].node); (yyval.node)->b = (yyvsp[0].node); }
#line 1467 "src/parser.tab.c"
    break;

  case 11: /* unmatched: "KUNG" '(' expression ')' matched "KUNDILI" unmatched  */
#line 86 "src/parser.y"
                                        { (yyval.node) = node_new(N_IF, (yylsp[-6]).first_line, (yylsp[-6]).first_column); (yyval.node)->a = (yyvsp[-4].node); (yyval.node)->b = (yyvsp[-2].node); (yyval.node)->c = (yyvsp[0].node); }
#line 1473 "src/parser.tab.c"
    break;

  case 12: /* unmatched: "SAMTANG" '(' expression ')' unmatched  */
#line 88 "src/parser.y"
                                        { (yyval.node) = node_new(N_WHILE, (yylsp[-4]).first_line, (yylsp[-4]).first_column); (yyval.node)->a = (yyvsp[-2].node); (yyval.node)->b = (yyvsp[0].node); }
#line 1479 "src/parser.tab.c"
    break;

  case 13: /* simple_statement: declaration '!'  */
#line 92 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-1].node); }
#line 1485 "src/parser.tab.c"
    break;

  case 14: /* simple_statement: expression '!'  */
#line 93 "src/parser.y"
                                        { (yyval.node) = node_new(N_EXPR_STMT, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->a = (yyvsp[-1].node); }
#line 1491 "src/parser.tab.c"
    break;

  case 15: /* simple_statement: printing '!'  */
#line 94 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-1].node); }
#line 1497 "src/parser.tab.c"
    break;

  case 16: /* simple_statement: block  */
#line 95 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1503 "src/parser.tab.c"
    break;

  case 17: /* simple_statement: '!'  */
#line 96 "src/parser.y"
                                        { (yyval.node) = node_new(N_EMPTY, (yylsp[0]).first_line, (yylsp[0]).first_column); }
#line 1509 "src/parser.tab.c"
    break;

  case 18: /* simple_statement: error '!'  */
#line 97 "src/parser.y"
                                        { (yyval.node) = node_new(N_EMPTY, (yylsp[0]).first_line, (yylsp[0]).first_column); yyerrok; }
#line 1515 "src/parser.tab.c"
    break;

  case 19: /* block: '{' statement_list '}'  */
#line 101 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-1].node); (yyval.node)->kind = N_BLOCK; (yyval.node)->line = (yylsp[-2]).first_line; (yyval.node)->col = (yylsp[-2]).first_column; }
#line 1521 "src/parser.tab.c"
    break;

  case 20: /* declaration: "ENTEGER" declarator_list  */
#line 105 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); (yyval.node)->line = (yylsp[-1]).first_line; (yyval.node)->col = (yylsp[-1]).first_column; }
#line 1527 "src/parser.tab.c"
    break;

  case 21: /* declarator_list: declarator_list ',' declarator  */
#line 109 "src/parser.y"
                                        { node_add((yyvsp[-2].node), (yyvsp[0].node)); (yyval.node) = (yyvsp[-2].node); }
#line 1533 "src/parser.tab.c"
    break;

  case 22: /* declarator_list: declarator  */
#line 110 "src/parser.y"
                                        { (yyval.node) = node_new(N_DECL, (yylsp[0]).first_line, (yylsp[0]).first_column); node_add((yyval.node), (yyvsp[0].node)); }
#line 1539 "src/parser.tab.c"
    break;

  case 23: /* declarator: "identifier"  */
#line 114 "src/parser.y"
                                        { (yyval.node) = node_new(N_DECLARATOR, (yylsp[0]).first_line, (yylsp[0]).first_column); (yyval.node)->name = (yyvsp[0].sval); }
#line 1545 "src/parser.tab.c"
    break;

  case 24: /* declarator: "identifier" '=' assign_expr  */
#line 115 "src/parser.y"
                                        { (yyval.node) = node_new(N_DECLARATOR, (yylsp[-2]).first_line, (yylsp[-2]).first_column); (yyval.node)->name = (yyvsp[-2].sval); (yyval.node)->a = (yyvsp[0].node); }
#line 1551 "src/parser.tab.c"
    break;

  case 25: /* printing: "PRENT" print_list  */
#line 119 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); (yyval.node)->line = (yylsp[-1]).first_line; (yyval.node)->col = (yylsp[-1]).first_column; }
#line 1557 "src/parser.tab.c"
    break;

  case 26: /* printing: "PRENT"  */
#line 120 "src/parser.y"
                                        { (yyval.node) = node_new(N_PRINT, (yylsp[0]).first_line, (yylsp[0]).first_column); }
#line 1563 "src/parser.tab.c"
    break;

  case 27: /* print_list: print_list ',' print_item  */
#line 124 "src/parser.y"
                                        { node_add((yyvsp[-2].node), (yyvsp[0].node)); (yyval.node) = (yyvsp[-2].node); }
#line 1569 "src/parser.tab.c"
    break;

  case 28: /* print_list: print_item  */
#line 125 "src/parser.y"
                                        { (yyval.node) = node_new(N_PRINT, (yylsp[0]).first_line, (yylsp[0]).first_column); node_add((yyval.node), (yyvsp[0].node)); }
#line 1575 "src/parser.tab.c"
    break;

  case 29: /* print_item: "string literal"  */
#line 129 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1581 "src/parser.tab.c"
    break;

  case 30: /* print_item: assign_expr  */
#line 130 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1587 "src/parser.tab.c"
    break;

  case 31: /* expression: expression ',' assign_expr  */
#line 134 "src/parser.y"
                                        { (yyval.node) = node_new(N_COMMA, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->a = (yyvsp[-2].node); (yyval.node)->b = (yyvsp[0].node); }
#line 1593 "src/parser.tab.c"
    break;

  case 32: /* expression: assign_expr  */
#line 135 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1599 "src/parser.tab.c"
    break;

  case 33: /* assign_expr: or_expr  */
#line 139 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1605 "src/parser.tab.c"
    break;

  case 34: /* assign_expr: "identifier" assign_op assign_expr  */
#line 140 "src/parser.y"
                                        { (yyval.node) = node_new(N_ASSIGN, (yylsp[-2]).first_line, (yylsp[-2]).first_column); (yyval.node)->name = (yyvsp[-2].sval); (yyval.node)->op = (yyvsp[-1].op); (yyval.node)->a = (yyvsp[0].node); }
#line 1611 "src/parser.tab.c"
    break;

  case 35: /* assign_op: '='  */
#line 144 "src/parser.y"
                                        { (yyval.op) = 0; }
#line 1617 "src/parser.tab.c"
    break;

  case 36: /* assign_op: "'+='"  */
#line 145 "src/parser.y"
                                        { (yyval.op) = OP_ADD; }
#line 1623 "src/parser.tab.c"
    break;

  case 37: /* assign_op: "'-='"  */
#line 146 "src/parser.y"
                                        { (yyval.op) = OP_SUB; }
#line 1629 "src/parser.tab.c"
    break;

  case 38: /* assign_op: "'*='"  */
#line 147 "src/parser.y"
                                        { (yyval.op) = OP_MUL; }
#line 1635 "src/parser.tab.c"
    break;

  case 39: /* assign_op: "'/='"  */
#line 148 "src/parser.y"
                                        { (yyval.op) = OP_DIV; }
#line 1641 "src/parser.tab.c"
    break;

  case 40: /* assign_op: "'%='"  */
#line 149 "src/parser.y"
                                        { (yyval.op) = OP_MOD; }
#line 1647 "src/parser.tab.c"
    break;

  case 41: /* or_expr: or_expr "OR" and_expr  */
#line 153 "src/parser.y"
                                        { (yyval.node) = node_new(N_OR, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->a = (yyvsp[-2].node); (yyval.node)->b = (yyvsp[0].node); }
#line 1653 "src/parser.tab.c"
    break;

  case 42: /* or_expr: and_expr  */
#line 154 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1659 "src/parser.tab.c"
    break;

  case 43: /* and_expr: and_expr "UG" eq_expr  */
#line 158 "src/parser.y"
                                        { (yyval.node) = node_new(N_AND, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->a = (yyvsp[-2].node); (yyval.node)->b = (yyvsp[0].node); }
#line 1665 "src/parser.tab.c"
    break;

  case 44: /* and_expr: eq_expr  */
#line 159 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1671 "src/parser.tab.c"
    break;

  case 45: /* eq_expr: eq_expr "'=='" rel_expr  */
#line 163 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_EQ, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1677 "src/parser.tab.c"
    break;

  case 46: /* eq_expr: eq_expr "'!='" rel_expr  */
#line 164 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_NE, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1683 "src/parser.tab.c"
    break;

  case 47: /* eq_expr: rel_expr  */
#line 165 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1689 "src/parser.tab.c"
    break;

  case 48: /* rel_expr: rel_expr '<' add_expr  */
#line 169 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_LT, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1695 "src/parser.tab.c"
    break;

  case 49: /* rel_expr: rel_expr '>' add_expr  */
#line 170 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_GT, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1701 "src/parser.tab.c"
    break;

  case 50: /* rel_expr: rel_expr "'<='" add_expr  */
#line 171 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_LE, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1707 "src/parser.tab.c"
    break;

  case 51: /* rel_expr: rel_expr "'>='" add_expr  */
#line 172 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_GE, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1713 "src/parser.tab.c"
    break;

  case 52: /* rel_expr: add_expr  */
#line 173 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1719 "src/parser.tab.c"
    break;

  case 53: /* add_expr: add_expr '+' mul_expr  */
#line 177 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_ADD, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1725 "src/parser.tab.c"
    break;

  case 54: /* add_expr: add_expr '-' mul_expr  */
#line 178 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_SUB, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1731 "src/parser.tab.c"
    break;

  case 55: /* add_expr: mul_expr  */
#line 179 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1737 "src/parser.tab.c"
    break;

  case 56: /* mul_expr: mul_expr '*' unary_expr  */
#line 183 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_MUL, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1743 "src/parser.tab.c"
    break;

  case 57: /* mul_expr: mul_expr '/' unary_expr  */
#line 184 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_DIV, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1749 "src/parser.tab.c"
    break;

  case 58: /* mul_expr: mul_expr '%' unary_expr  */
#line 185 "src/parser.y"
                                        { (yyval.node) = mk_bin(OP_MOD, (yyvsp[-2].node), (yyvsp[0].node), (yylsp[-1]).first_line, (yylsp[-1]).first_column); }
#line 1755 "src/parser.tab.c"
    break;

  case 59: /* mul_expr: unary_expr  */
#line 186 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1761 "src/parser.tab.c"
    break;

  case 60: /* unary_expr: primary  */
#line 190 "src/parser.y"
                                        { (yyval.node) = (yyvsp[0].node); }
#line 1767 "src/parser.tab.c"
    break;

  case 61: /* unary_expr: "identifier" "'++'"  */
#line 191 "src/parser.y"
                                        { (yyval.node) = node_new(N_INCDEC, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->name = (yyvsp[-1].sval); (yyval.node)->op = OP_POSTINC; }
#line 1773 "src/parser.tab.c"
    break;

  case 62: /* unary_expr: "identifier" "'--'"  */
#line 192 "src/parser.y"
                                        { (yyval.node) = node_new(N_INCDEC, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->name = (yyvsp[-1].sval); (yyval.node)->op = OP_POSTDEC; }
#line 1779 "src/parser.tab.c"
    break;

  case 63: /* unary_expr: "'++'" "identifier"  */
#line 193 "src/parser.y"
                                        { (yyval.node) = node_new(N_INCDEC, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->name = (yyvsp[0].sval); (yyval.node)->op = OP_PREINC; }
#line 1785 "src/parser.tab.c"
    break;

  case 64: /* unary_expr: "'--'" "identifier"  */
#line 194 "src/parser.y"
                                        { (yyval.node) = node_new(N_INCDEC, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->name = (yyvsp[0].sval); (yyval.node)->op = OP_PREDEC; }
#line 1791 "src/parser.tab.c"
    break;

  case 65: /* unary_expr: '-' unary_expr  */
#line 195 "src/parser.y"
                                        { (yyval.node) = node_new(N_UNOP, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->op = OP_NEG; (yyval.node)->a = (yyvsp[0].node);
                                          if ((yyvsp[0].node)->kind == N_INT) (yyvsp[0].node)->op = 1; /* literal written right after '-' */ }
#line 1798 "src/parser.tab.c"
    break;

  case 66: /* unary_expr: '+' unary_expr  */
#line 197 "src/parser.y"
                                        { (yyval.node) = node_new(N_UNOP, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->op = OP_PLUS; (yyval.node)->a = (yyvsp[0].node); }
#line 1804 "src/parser.tab.c"
    break;

  case 67: /* unary_expr: "DILI" unary_expr  */
#line 198 "src/parser.y"
                                        { (yyval.node) = node_new(N_UNOP, (yylsp[-1]).first_line, (yylsp[-1]).first_column); (yyval.node)->op = OP_NOT; (yyval.node)->a = (yyvsp[0].node); }
#line 1810 "src/parser.tab.c"
    break;

  case 68: /* primary: "identifier"  */
#line 202 "src/parser.y"
                                        { (yyval.node) = mk_var((yyvsp[0].sval), (yylsp[0]).first_line, (yylsp[0]).first_column); }
#line 1816 "src/parser.tab.c"
    break;

  case 69: /* primary: "integer literal"  */
#line 203 "src/parser.y"
                                        { (yyval.node) = node_new(N_INT, (yylsp[0]).first_line, (yylsp[0]).first_column); (yyval.node)->ival = (yyvsp[0].ival); }
#line 1822 "src/parser.tab.c"
    break;

  case 70: /* primary: '(' expression ')'  */
#line 204 "src/parser.y"
                                        { (yyval.node) = (yyvsp[-1].node); (yyval.node)->paren = 1; }
#line 1828 "src/parser.tab.c"
    break;


#line 1832 "src/parser.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;
  *++yylsp = yyloc;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken, &yylloc};
        if (yyreport_syntax_error (&yyctx) == 2)
          YYNOMEM;
      }
    }

  yyerror_range[1] = yylloc;
  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, &yylloc);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, &yylloc);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 207 "src/parser.y"


/* Track the previous token's end so "missing '!'" can point just after it. */
static int prev_end_line = 1, prev_end_col = 1, cur_end_line = 1, cur_end_col = 1;
static char prev_text[48], cur_text[48];  /* source text of the previous and current token */
extern char *yytext;
static int stmt_kw;
static int last_syntax_line;   /* line of the last syntax error reported */   /* PRENT or ENTEGER while inside such a statement, else 0 */
extern int g_close_matched;
int yylex(void) {
  int t = real_yylex();
  if (t == PRENT || t == ENTEGER) stmt_kw = t;
  else if (t == '!' || t == '{' || t == '}' || t == KUNG || t == SAMTANG || t == KUNDILI) stmt_kw = 0;
  memcpy(prev_text, cur_text, sizeof prev_text);
  snprintf(cur_text, sizeof cur_text, "%s", t ? yytext : "");
  prev_end_line = cur_end_line; prev_end_col = cur_end_col;
  cur_end_line = yylloc.last_line; cur_end_col = yylloc.last_column + 1;
  return t;
}

static const char *pretty(yysymbol_kind_t s) {
  switch (s) {
    case YYSYMBOL_YYEOF: return "end of program";
    case YYSYMBOL_YYerror: return "error";
    default: break;
  }
  return yysymbol_name(s);
}

extern int g_brace_lines[256];
extern int g_brace_depth;
static int line_has_lex_error(int line) {
  for (int i = 0; i < g_ndiags; i++)
    if (g_diags[i].phase == PH_LEXICAL && g_diags[i].line == line) return 1;
  return 0;
}

/* show a token in a message: punctuation in quotes, words and literals as they are */
static const char *show(const char *t) {
  static char bufs[2][64];
  static int which = 0;
  which ^= 1;
  if (!t[0]) return "the end of the program";
  if (t[0] == '"' || t[0] == '_' || (t[0] >= 'A' && t[0] <= 'Z') || (t[0] >= 'a' && t[0] <= 'z') || (t[0] >= '0' && t[0] <= '9'))
    return t;
  snprintf(bufs[which], sizeof bufs[which], "'%s'", t);
  return bufs[which];
}

static char char_after(int line, int col) {
  if (line < 1 || line > g_nsrc_lines) return 0;
  const char *s = g_src_lines[line - 1];
  int c = 1;
  for (const char *q = s; *q; q++) {
    if (((unsigned char)*q & 0xC0) == 0x80) continue;
    if (c == col) return q[1];
    c++;
  }
  return 0;
}

static int has_expected(yysymbol_kind_t *e, int n, const char *name) {
  for (int i = 0; i < n; i++) if (!strcmp(yysymbol_name(e[i]), name)) return 1;
  return 0;
}

static int report_syntax_error(const yypcontext_t *ctx) {
  if (++syntax_errors > 25) return 0;
  enum { MAXEXP = 12 };
  yysymbol_kind_t expected[MAXEXP];
  int n = yypcontext_expected_tokens(ctx, expected, MAXEXP);
  yysymbol_kind_t got = yypcontext_token(ctx);
  const YYLTYPE *loc = yypcontext_location(ctx);
  int expects_bang = 0;
  for (int i = 0; i < n; i++) {
    if (strcmp(yysymbol_name(expected[i]), "'!'") == 0) expects_bang = 1;
  }
  const char *gotname = yysymbol_name(got);
  /* a bad character or literal already explains this line: do not pile on */
  if (line_has_lex_error(loc->first_line) || line_has_lex_error(prev_end_line)) return 0;

  Buf b; buf_init(&b);
  #define HAS(name) has_expected(expected, n, name)
  int is_value = got == YYSYMBOL_STRING || got == YYSYMBOL_INT || got == YYSYMBOL_IDENT;
  int is_stmt_kw = got == YYSYMBOL_ENTEGER || got == YYSYMBOL_PRENT || got == YYSYMBOL_KUNG || got == YYSYMBOL_SAMTANG;
  int is_kw = is_stmt_kw || got == YYSYMBOL_KUNDILI || got == YYSYMBOL_UG || got == YYSYMBOL_OR || got == YYSYMBOL_DILI;
  if (got == YYSYMBOL_KUNDILI) {
    if (!strcmp(prev_text, ")"))
      buf_puts(&b, "KUNG needs a statement before KUNDILI (write { } or ! for an empty body)");
    else
      buf_puts(&b, "KUNDILI without a matching KUNG");
  } else if (!strcmp(gotname, "'}'") && syntax_errors > 1) {
    buf_free(&b); /* almost always a consequence of the previous error */
    return 0;
  } else if (!strcmp(gotname, "'}'") && !HAS("'}'") && expects_bang && g_close_matched) {
    /* the '}' closes a real block: the statement before it lacks its '!' */
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col, "expected '!' at the end of the statement (before '}')");
    buf_free(&b);
    return 0;
  } else if (!strcmp(gotname, "'}'") && !HAS("'}'")) {
    buf_puts(&b, "unmatched '}': there is no '{' for it to close");
  } else if (got == YYSYMBOL_YYEOF && syntax_errors > 1 && g_brace_depth == 0) {
    buf_free(&b);
    return 0;
  } else if (got == YYSYMBOL_YYEOF && g_brace_depth > 0) {
    int open_line = g_brace_lines[g_brace_depth - 1 < 256 ? g_brace_depth - 1 : 255];
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col,
         "missing '}': the block opened with '{' on line %d is never closed", open_line);
    buf_free(&b);
    return 0;
  } else if (got == YYSYMBOL_YYEOF && expects_bang) {
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col, "expected '!' at the end of the statement");
    buf_free(&b);
    return 0;
  } else if (HAS("')'") && !HAS("identifier")) {
    buf_printf(&b, "missing ')' before %s", show(cur_text));
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(gotname, "'!'") &&
             (isalnum((unsigned char)char_after(loc->first_line, loc->first_column)) || char_after(loc->first_line, loc->first_column) == '(' ||
              char_after(loc->first_line, loc->first_column) == '_')) {
    buf_puts(&b, "'!' ends a statement in BaiScript, so it cannot mean NOT: write DILI for logical NOT (for example DILI a)");
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(prev_text, "=") && (!strcmp(gotname, "'>'") || !strcmp(gotname, "'<'"))) {
    buf_printf(&b, "'=%c' is not an operator; did you mean '%c='?", gotname[1], gotname[1]);
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(prev_text, "<") && !strcmp(gotname, "'>'")) {
    buf_puts(&b, "'<>' is not an operator; did you mean '!=' (not equal)?");
  } else if (HAS("identifier") && HAS("integer literal") && !strcmp(prev_text, "==") && !strcmp(gotname, "'='")) {
    buf_puts(&b, "'===' is not an operator; did you mean '=='?");
  } else if (HAS("identifier") && HAS("integer literal") && got == YYSYMBOL_STRING && !HAS("string literal")) {
    buf_printf(&b, "a string cannot be used as a value: strings can only be printed, e.g. PRENT %s!", show(cur_text));
  } else if (HAS("identifier") && HAS("integer literal")) {
    if (is_kw)
      buf_printf(&b, "%s is a reserved word, not a value: expected %s", cur_text, HAS("string literal") ? "a value or a string" : "an expression");
    else if (!strcmp(gotname, "','"))
      buf_printf(&b, "missing %s before ','", HAS("string literal") ? "a print item" : "an expression");
    else
      buf_printf(&b, "expected %s before %s", HAS("string literal") ? "a value or a string" : "an expression",
                 show(cur_text));
  } else if (!strcmp(gotname, "')'") && !HAS("')'") && syntax_errors > 1 && loc->first_line == last_syntax_line) {
    buf_free(&b);  /* the earlier error on this line already broke the parentheses */
    return 0;
  } else if (!strcmp(gotname, "')'") && !HAS("')'")) {
    buf_puts(&b, "unmatched ')': there is no '(' for it to close");
  } else if (HAS("identifier") && is_kw) {
    buf_printf(&b, "%s is a reserved word and cannot be used as a variable name", show(cur_text));
  } else if (HAS("identifier")) {
    buf_printf(&b, "expected a variable name before %s", show(cur_text));
  } else if (expects_bang && (!strcmp(gotname, "'='") || !strcmp(gotname, "'+='") || !strcmp(gotname, "'-='") ||
             !strcmp(gotname, "'*='") || !strcmp(gotname, "'/='") || !strcmp(gotname, "'%='"))) {
    buf_printf(&b, "only a variable can be assigned: the left side of %s must be a variable name", gotname);
  } else if ((!strcmp(gotname, "'++'") || !strcmp(gotname, "'--'")) && expects_bang) {
    buf_printf(&b, "%s can only be applied to a variable", gotname);
  } else if (expects_bang && got != YYSYMBOL_YYEOF && loc->first_line > prev_end_line) {
    /* the statement on the previous line was not terminated */
    diag(SEV_ERROR, PH_SYNTAX, prev_end_line, prev_end_col,
         "expected '!' at the end of the statement (before %s on line %d)", cur_text, loc->first_line);
    buf_free(&b);
    return 0;
  } else if (expects_bang && is_stmt_kw) {
    buf_printf(&b, "expected '!' before %s", show(cur_text));
  } else if (expects_bang && !strcmp(gotname, "','") && (!strcmp(prev_text, "PRENT"))) {
    buf_puts(&b, "missing a print item before ','");
  } else if (expects_bang && got == YYSYMBOL_STRING && stmt_kw != PRENT) {
    buf_printf(&b, "a string cannot be used as a value: strings can only be printed, e.g. PRENT %s!", show(cur_text));
  } else if (expects_bang && is_value && (stmt_kw == PRENT || stmt_kw == ENTEGER)) {
    buf_printf(&b, "missing ',' between %s and %s (or a missing '!' to end the statement)", show(prev_text), show(cur_text));
  } else if (expects_bang && is_value) {
    buf_printf(&b, "missing an operator (such as + or =) or a '!' between %s and %s", show(prev_text), show(cur_text));
  } else if (got == YYSYMBOL_STRING) {
    buf_printf(&b, "unexpected string %s: did you forget PRENT? (strings can only be printed, e.g. PRENT %s!)", show(cur_text), show(cur_text));
  } else {
    buf_printf(&b, "unexpected %s", pretty(got));
    if (n > 0 && n < MAXEXP) {
      buf_puts(&b, "; expected ");
      for (int i = 0; i < n; i++) {
        if (i) buf_puts(&b, i == n - 1 ? " or " : ", ");
        buf_puts(&b, pretty(expected[i]));
      }
    }
  }
  #undef HAS
  last_syntax_line = loc->first_line;
  diag(SEV_ERROR, PH_SYNTAX, loc->first_line, loc->first_column, "%s", b.s);
  buf_free(&b);
  return 0;
}

static int yyreport_syntax_error(const yypcontext_t *ctx) { return report_syntax_error(ctx); }

void yyerror(const char *s) {
  if (strstr(s, "memory exhausted")) s = "the program is nested too deeply for the parser";
  diag(SEV_ERROR, PH_SYNTAX, yylloc.first_line, yylloc.first_column, "%s", s);
}

int bai_parse(const char *src) {
  syntax_errors = 0;
  stmt_kw = 0;
  last_syntax_line = 0;
  prev_end_line = prev_end_col = cur_end_line = cur_end_col = 1;
  prev_text[0] = cur_text[0] = 0;
  g_ast = NULL;
  lexer_begin(src);
  int r = yyparse();
  lexer_end();
  return r;
}
