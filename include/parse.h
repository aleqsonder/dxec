#ifndef UDE_PARSER_H
#define UDE_PARSER_H

#include <stdio.h>

#include "status.h"
#include "collector.h"


// <error>

struct ude_parsing_error_handler;

struct ude_loc { unsigned line, column; };

enum ude_syntax_error_type {
	UDE_SYNTAX_BAD_KEY,
	UDE_SYNTAX_KEY_LEADING_WHITESPACE,
	UDE_SYNTAX_UNTERMINATED_QUOTE
};

void ude_parsing_error_syntax(
	struct ude_parsing_error_handler *,
	enum ude_syntax_error_type,
	const struct ude_loc *,
	const char *token);

void ude_parsing_error_sys(
	struct ude_parsing_error_handler *,
	int sys_errno,
	const struct ude_loc *,
	const char *token);

// </error>


enum ude_status ude_parse(
	FILE *in,
	struct ude_collector *,
	struct ude_parsing_error_handler *);

#endif
