#ifndef DBH_CONFIG_H
#define DBH_CONFIG_H
#ifdef DYNBH
#ifdef PERSIST_CONTROLLER

#include <uci.h>

#include "dynbh.h"

int dynbh_config_set_controller_select(enum cntlr_discovery_mode mode,
				     bool autostart, bool local);
#endif
#endif
#endif
