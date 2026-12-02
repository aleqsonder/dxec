#ifndef UDE_PARSER_H
#define UDE_PARSER_H

#include <stdio.h>
#include "collector.h"

struct ude_parser;
void ude_parse(
	struct ude_parser *,
	struct ude_collector *,
	FILE *in,
	const char *source_name);

#endif
