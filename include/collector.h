#ifndef UDE_COLLECTOR_H
#define UDE_COLLECTOR_H

#include <stdbool.h>
#include "status.h"

struct ude_collector;

enum ude_status ude_collect(
	struct ude_collector *,
	const char *key,
	const char *value);

#endif
