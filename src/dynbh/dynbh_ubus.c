
#ifdef DYNBH
#include "dynbh_ubus.h"

#include <libubox/list.h>
#include <easy/easy.h>
#include <linux/if.h>

#include "agent.h"
#include "dynbh.h"
#include "../utils/debug.h"

static void i1905_modif(struct agent *a, struct ethport *port, bool add)
{
	const char *fn = (add ? "add_interface" : "del_interface");
	uint32_t uobj_id = WIFI_OBJECT_INVALID;
	struct blob_buf bb = {0};
	char objname[32];
	int ret;

	snprintf(objname, sizeof(objname), "ieee1905.al.%s", port->ifname);
	uobj_id = ubus_get_object(a->ubus_ctx, objname);
	if ((uobj_id == WIFI_OBJECT_INVALID && !add) ||
	    (uobj_id != WIFI_OBJECT_INVALID && add)) {
		agnt_trace(LOG_DYNBH, "%s: NO-OP case, objid:%u add:%d objname:%s\n", __func__,
			    uobj_id, add, objname);
		return;
	}

	uobj_id = ubus_get_object(a->ubus_ctx, "ieee1905");
	if (uobj_id == WIFI_OBJECT_INVALID) {
		agnt_err(LOG_DYNBH, "%s: ieee1905 not present\n", __func__);
		return;
	}

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "ifname", port->ifname);
	ret = ubus_call_object_args(a->ubus_ctx, uobj_id, &bb, fn, NULL, NULL);
	if (ret)
		agnt_dbg(LOG_DYNBH, "%s: Failed to get '%s' (ret = %d) name:ieee1905\n", __func__, fn, ret);
	blob_buf_free(&bb);
}

void i1905_addif(struct agent *a, struct ethport *port)
{
	i1905_modif(a, port, true);
}

void i1905_delif(struct agent *a, struct ethport *port)
{
	i1905_modif(a, port, false);
}

int dynbhd_status(struct ubus_context *ctx, struct ubus_object *obj,
			struct ubus_request_data *req, const char *method,
			struct blob_attr *msg)
{
	struct agent *a = container_of(obj, struct agent, obj);
	struct dynbh_ctx *c = &a->dbh;
	struct blob_buf bb;
	struct ethport *port = NULL;
	void *ar;

	memset(&bb, 0, sizeof(bb));
	blob_buf_init(&bb, 0);

	blobmsg_add_u8(&bb, "enabled", dynbh_is_enabled(a));

	ar = blobmsg_open_array(&bb, "ports");
	list_for_each_entry(port, &c->ethportlist, list) {
		void *t;

		t = blobmsg_open_table(&bb, "");
		blobmsg_add_string(&bb, "ifname", port->ifname);
		blobmsg_add_u8(&bb, "connected", (port->operstate == IF_OPER_UP));
		blobmsg_add_string(&bb, "state", port_state_to_str(port->state));

		blobmsg_close_table(&bb, t);
	}

	blobmsg_close_array(&bb, ar);

	ubus_send_reply(ctx, req, bb.head);
	blob_buf_free(&bb);
	return UBUS_STATUS_OK;
}

#if 0
int dynbh_publish_object(struct agent *a, const char *objname)
{
	struct ubus_object *obj;
	struct ubus_object_type *obj_type;
	struct ubus_method *obj_methods;
	struct ubus_method m[] = {
		UBUS_METHOD_NOARG("status", dynbhd_status),
	};
	struct dynbh_ctx *ctx = &a->dbh;
	int num_methods = ARRAY_SIZE(m);
	int ret;

	obj = &ctx->obj;
	memset(obj, 0, sizeof(*obj));

	obj_type = calloc(1, sizeof(struct ubus_object_type));
	if (!obj_type)
		return -1;

	obj_methods = calloc(num_methods, sizeof(struct ubus_method));
	if (!obj_methods) {
		free(obj_type);
		return -1;
	}

	obj->name = objname;
	memcpy(obj_methods, m, num_methods * sizeof(struct ubus_method));
	obj->methods = obj_methods;
	obj->n_methods = num_methods;

	obj_type->name = obj->name;
	obj_type->n_methods = obj->n_methods;
	obj_type->methods = obj->methods;
	obj->type = obj_type;

	ret = ubus_add_object(a->ubus_ctx, obj);
	if (ret) {
		err("Failed to add '%s' err = %s\n",
				objname, ubus_strerror(ret));
		free(obj_methods);
		free(obj_type);
		return ret;
	}

	err("Published '%s' object\n", objname);

	return 0;
}
#endif
#endif
