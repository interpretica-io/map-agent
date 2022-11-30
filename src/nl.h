#ifndef MAPAGENT_NL_H
#define MAPAGENT_NL_H

struct nl_sock *nl_init_main_sock(struct agent *a);
void nl_free_main_sock(struct nl_sock *sk);
void nl_check_vlan(struct agent *a, bool reconf);
void nl_event_uloop_cb(struct uloop_fd *fd, unsigned int events);
int nl_loop(void);

extern bool ts_need_reconfig;

#endif /* MAPAGENT_NL_H */
