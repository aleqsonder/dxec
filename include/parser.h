#ifndef UDE_PARSER_H
#define UDE_PARSER_H

#include <stdio.h>


// <parse_err>

#ifndef UDE_PARSE_ERROR_TOKEN_SIZE_MAX
#define UDE_PARSE_ERROR_TOKEN_SIZE_MAX 128
#endif

enum ude_parse_err_type {
	UDE_PRSERR_SYNTAX,
	UDE_PRSERR_IO,
	UDE_PRSERR_NOMEM,
};

enum ude_syntax_err_type {
	UDE_SYN_BAD_NAME,
	UDE_SYN_UNTERMINATED_QUOTE,
};

struct ude_parse_err {
	enum ude_parse_err_type status;

	union {
		enum ude_syntax_err_type syntax;
		int sys_errno;
	};

	const char *source;
	unsigned line, column;
	char token[UDE_PARSE_ERROR_TOKEN_SIZE_MAX];
};

struct ude_parse_err_list {
	struct ude_parse_err_list *next;
	struct ude_parse_err err;
};

// </parse_err>


// <keyval>

struct ude_keyval { char *key, *value; };

struct ude_keyval_list {
	struct ude_keyval_list *next;
	struct ude_keyval keyval;
};

// </keyval>


struct ude_parse_err_list *ude_parse(FILE *in, struct ude_keyval_list **);

#endif
