#ifndef DBH_NL_H
#define DBH_NL_H

#ifdef DYNBH
#include <stdbool.h>
#include <netlink/netlink.h>

struct agent;

int dynbh_handle_nlevents_link(struct agent *a, struct nlmsghdr *hdr, bool add);
#endif
#endif
