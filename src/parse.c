#include <assert.h>
#include <ctype.h>
#include "parse.h"

#ifndef BUFSIZE
#define BUFSIZE 256
#endif


// <utils>

inline static int imax(int l, int r) { return l < r ? r : l; }

// </utils>


// <state_machine>

enum ude_parser_state {
	UDE_PRS_FINISH,
	UDE_PRS_BLANK,
	UDE_PRS_EMPTY_LINE,
	UDE_PRS_COMMENT,
	UDE_PRS_KEY,
	UDE_PRS_VALUE,
	UDE_PRS_QUOTED,
	UDE_PRS_UNQUOTED
};

struct state_machine {
	enum ude_parser_state state;
	FILE *in;
	struct ude_collector *collector;
	struct ude_parsing_error_handler *errhandler;
	struct ude_loc loc;
	unsigned offset;
	char buffer[BUFSIZE];
};

static int peek(struct state_machine *);
static int pop(struct state_machine *);
static char *text(struct state_machine *);

static enum ude_status blank(struct state_machine *);
static enum ude_status empty_line(struct state_machine *);
static enum ude_status comment(struct state_machine *);
static enum ude_status key(struct state_machine *);
static enum ude_status value(struct state_machine *);
static enum ude_status quoted(struct state_machine *);
static enum ude_status unquoted(struct state_machine *);

// </state_machine>


enum ude_status ude_parse(
	FILE *in,
	struct ude_collector *collector,
	struct ude_parsing_error_handler *errhandler
) {
	assert(in);
	assert(collector);
	assert(errhandler);

	struct state_machine machine = {
		.state = UDE_PRS_BLANK,
		.in = in,
		.collector = collector,
		.errhandler = errhandler,
		.loc = { .line = 1, .column = 1 },
		.offset = 0 };

	enum ude_status status = UDE_OK;

	while (status != UDE_FATAL && machine.state != UDE_PRS_FINISH) {
		switch (machine.state) {
		case UDE_PRS_BLANK:
			status = imax(status, blank(&machine));
			break;
		case UDE_PRS_EMPTY_LINE:
			status = imax(status, empty_line(&machine));
			break;
		case UDE_PRS_COMMENT:
			status = imax(status, comment(&machine));
			break;
		case UDE_PRS_KEY:
			status = imax(status, key(&machine));
			break;
		case UDE_PRS_VALUE:
			status = imax(status, value(&machine));
			break;
		case UDE_PRS_QUOTED:
			status = imax(status, quoted(&machine));
			break;
		case UDE_PRS_UNQUOTED:
			status = imax(status, unquoted(&machine));
			break;
		default:
			status = UDE_FATAL;
			break;
		}
	}

	return status;
}


// <state_machine-impl>

enum ude_status blank(struct state_machine *machine) {
	assert(machine);

	const char c = peek(machine);
	if (isspace(c)) {
		machine->state = UDE_PRS_EMPTY_LINE;
	} else if (isalpha(c)) {
		machine->state = UDE_PRS_KEY;
	} else {
		ude_parsing_error_syntax(
			machine->errhandler,
			UDE_SYNTAX_BAD_KEY,
			&machine->loc,
			text(machine));
		return UDE_FATAL;
	}

	return UDE_OK;
}

enum ude_status empty_line(struct state_machine *machine) {
	assert(machine);

	char c;
	while (isspace(c = pop(machine)));

	switch (c) {
	case '#':
		machine->state = UDE_PRS_COMMENT;
		break;
	case '\n':
		machine->state = UDE_PRS_BLANK;
		break;
	default:
		ude_parsing_error_syntax(
			machine->errhandler,
			UDE_SYNTAX_KEY_LEADING_WHITESPACE,
			&machine->loc,
			text(machine));
		return UDE_FATAL;
	}

	return UDE_OK;
}

// </state_machine-impl>
