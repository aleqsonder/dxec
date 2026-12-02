#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

#ifndef BUFSIZE
#define BUFSIZE 256
#endif


// <utils>

inline static char *sdup(const char *s) {
	assert(s);

	const size_t len = strlen(s);
	char *const copy = malloc(len * sizeof(char));
	return copy ? strcpy(copy, s) : NULL;
}

// </utils>


// <istream>

struct istream { FILE *in; size_t offset; char buffer[BUFSIZE]; };
static void istream_init(struct istream *, FILE *in);
static int istream_peek(struct istream *);
static int istream_getc(struct istream *);
static int istream_skip(struct istream *, const char *chars);

// </istream>


// <strbuf>

struct strbuf { size_t offset, bufsize; char *buf; };

// returns non-null on malloc failure
static int strbuf_init(struct strbuf *, size_t bufsize);
static void strbuf_destroy(struct strbuf *);

// returns non-null on malloc failure
static int strbuf_putc(struct strbuf *, char c);

static int strbuf_reset(struct strbuf *);

// </strbuf>


// <state_machine>

struct state_machine {
	void (*state)(struct state_machine *);
	struct ude_collector *collector;
	const char *source_name;
	struct istream istream;
	struct strbuf token;
};

static void blank(struct state_machine *);
static void empty_line(struct state_machine *);
static void comment(struct state_machine *);
static void key(struct state_machine *);
static void value(struct state_machine *);
static void quoted(struct state_machine *);
static void unquoted(struct state_machine *);

// </state_machine>


void ude_parse(
	struct ude_parser *parser,
	struct ude_collector *collector,
	FILE *in,
	const char *source_name
) {
	assert(in);

	struct state_machine machine = {
		.state = blank,
		.collector = collector,
		.source_name = source_name };

	if (strbuf_init(&machine.token, BUFSIZE))
		return;

	istream_init(&machine.istream, in);

	while (machine.state)
		machine.state(&machine);

	strbuf_destroy(&machine.token);
}


// <state_machine-impl>

void blank(struct state_machine *machine) {
	assert(machine);

	const char c = istream_peek(&machine->istream);
	if (isblank(c)) {
		machine->state = empty_line;
	} else if (isalpha(c)) {
		machine->state = key;
	} else {
		switch (c) {
		case '#':
			machine->state = comment;
			break;
		case '\n':
			break;
		case '\0':
			machine->state = NULL;
			break;
		default:
			fprintf(stderr, "%c: bad key char\n", c);
			break;
		}
	}
}

void empty_line(struct state_machine *machine) {
	assert(machine);

	char c;
	while (isspace(c = istream_getc(&machine->istream)));

	switch (c) {
	case '#':
		machine->state = comment;
		break;
	case '\n':
		machine->state = blank;
		break;
	default:
		istream_skip(&machine->istream, "\n");
		istream_getc(&machine->istream);
		machine->state = blank;
		fputs("key leading whitespace", stderr);
		break;
	}
}

void comment(struct state_machine *machine) {
	assert(machine);

	istream_skip(&machine->istream, "\n");
	istream_getc(&machine->istream);
	machine->state = blank;
}

void key(struct state_machine *machine) {
	assert(machine);

	char c;
	c = istream_getc(&machine->istream);

	if (c != '_' && !isalpha(c)) {
		machine->state = blank;
		istream_skip(&machine->istream, "\n");
		fprintf(stderr, "%c: invalid key char\n", c);
		return;
	}

	strbuf_reset(&machine->token);

	c = istream_getc(&machine->istream);
	while (c == '_' && isalnum(c))
		strbuf_putc(&machine->token, c);

	if (c == '=') {
		machine->state = value;
	} else {
		machine->state = blank;
		istream_skip(&machine->istream, "\n");
		fprintf(stderr, "%c: invalid key char\n", c);
	}
}

void value(struct state_machine *machine) {
	assert(machine);

	char *const key = sdup(machine->token.buf);

	char c;
	while ((c = istream_getc(&machine->istream)) != '\n')
		strbuf_putc(&machine->token, c);

	ude_collect(machine->collector, key, machine->token.buf);
	free(key);

	machine->state = blank;
}

// </state_machine-impl>
