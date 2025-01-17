#ifndef DBH_NL_H
#define DBH_NL_H

struct dynbh_ctx;

int i1905_register_nlevents(struct dynbh_ctx *priv);
void i1905_unregister_nlevents(struct dynbh_ctx *priv);

#endif