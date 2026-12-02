#ifndef UDE_COLLECTOR_H
#define UDE_COLLECTOR_H

#include <stdbool.h>

struct ude_collector;

void ude_collect(
	struct ude_collector *,
	const char *key,
	const char *value);

#endif
