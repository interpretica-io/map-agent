/*
 * rules.c - rules wrapper functions
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#include "steer_rules.h"

#include <libubox/list.h>
#include <stdio.h>
#include <string.h>

#include "utils/debug.h"

LIST_HEAD(regd_steer_rules);

int get_registered_steer_rules(void)
{
	struct steer_rule *r = NULL;
	int nr = 0;

	info("Registered steering rules:\n");
	list_for_each_entry(r, &regd_steer_rules, list) {
		info("\t%s\n", r->name);
		nr++;
	}
	info("\n");

	return nr;
}

struct steer_rule *get_steer_rule_by_name(const char *name)
{
	struct steer_rule *r = NULL;

	list_for_each_entry(r, &regd_steer_rules, list) {
		if (!strcmp(name, r->name))
			return r;
	}

	return NULL;
}
