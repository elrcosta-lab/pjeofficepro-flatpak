#include <dbus/dbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

static DBusConnection *conn;
static pid_t parent_pid;

/* ---------- SNI ---------- */
static void send_empty_reply(DBusMessage *msg) {
    DBusMessage *reply = dbus_message_new_method_return(msg);
    dbus_connection_send(conn, reply, NULL);
    dbus_message_unref(reply);
}

static DBusHandlerResult handle_sni_get(DBusMessage *msg) {
    DBusMessageIter args;
    const char *prop = NULL;
    if (dbus_message_iter_init(msg, &args)) {
        dbus_message_iter_next(&args);
        dbus_message_iter_get_basic(&args, &prop);
    }
    DBusMessage *reply = dbus_message_new_method_return(msg);
    DBusMessageIter r, v;
    dbus_message_iter_init_append(reply, &r);

    const char *strval = "";
    dbus_bool_t boolval = FALSE;
    dbus_uint32_t uintval = 0;
    int is_str = 1, is_bool = 0, is_uint = 0, is_objpath = 0, is_array_str = 0;
    const char *objpath = "/MenuBar";

    if (prop && strcmp(prop, "Category") == 0) strval = "ApplicationStatus";
    else if (prop && strcmp(prop, "Id") == 0) strval = "pjeoffice";
    else if (prop && strcmp(prop, "Title") == 0) strval = "PJeOffice Pro";
    else if (prop && strcmp(prop, "Status") == 0) strval = "Active";
    else if (prop && strcmp(prop, "IconName") == 0) strval = "br.jus.cnj.PJeOffice";
    else if (prop && strcmp(prop, "IconAccessibleDesc") == 0) strval = "PJeOffice Pro";
    else if (prop && strcmp(prop, "OverlayIconName") == 0) strval = "";
    else if (prop && strcmp(prop, "AttentionIconName") == 0) strval = "";
    else if (prop && strcmp(prop, "ItemIsMenu") == 0) { is_str = 0; is_bool = 1; boolval = TRUE; }
    else if (prop && strcmp(prop, "WindowId") == 0) { is_str = 0; is_uint = 1; uintval = 0; }
    else if (prop && strcmp(prop, "Menu") == 0) { is_str = 0; is_objpath = 1; }

    if (is_bool) {
        dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "b", &v);
        dbus_message_iter_append_basic(&v, DBUS_TYPE_BOOLEAN, &boolval);
        dbus_message_iter_close_container(&r, &v);
    } else if (is_uint) {
        dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "u", &v);
        dbus_message_iter_append_basic(&v, DBUS_TYPE_UINT32, &uintval);
        dbus_message_iter_close_container(&r, &v);
    } else if (is_objpath) {
        dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "o", &v);
        dbus_message_iter_append_basic(&v, DBUS_TYPE_OBJECT_PATH, &objpath);
        dbus_message_iter_close_container(&r, &v);
    } else {
        dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "s", &v);
        dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &strval);
        dbus_message_iter_close_container(&r, &v);
    }
    dbus_connection_send(conn, reply, NULL);
    dbus_message_unref(reply);
    return DBUS_HANDLER_RESULT_HANDLED;
}

static DBusHandlerResult handle_sni_getall(DBusMessage *msg) {
    DBusMessage *reply = dbus_message_new_method_return(msg);
    DBusMessageIter r, arr;
    dbus_message_iter_init_append(reply, &r);
    dbus_message_iter_open_container(&r, DBUS_TYPE_ARRAY, "{sv}", &arr);

    const char *keys[] = {"Category","Id","Title","Status","IconName","IconAccessibleDesc",
                          "OverlayIconName","AttentionIconName","ItemIsMenu","WindowId","Menu"};
    const char *vals[] = {"ApplicationStatus","pjeoffice","PJeOffice Pro","Active",
                          "br.jus.cnj.PJeOffice","PJeOffice Pro","","","",
                          "","/"};
    for (int i = 0; i < 11; i++) {
        DBusMessageIter entry, v;
        dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
        const char *k = keys[i];
        dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k);
        if (i == 8) { /* ItemIsMenu bool */
            dbus_bool_t b = TRUE;
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "b", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_BOOLEAN, &b);
            dbus_message_iter_close_container(&entry, &v);
        } else if (i == 9) { /* WindowId uint32 */
            dbus_uint32_t u = 0;
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "u", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_UINT32, &u);
            dbus_message_iter_close_container(&entry, &v);
        } else if (i == 10) { /* Menu object path */
            const char *p = "/MenuBar";
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "o", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_OBJECT_PATH, &p);
            dbus_message_iter_close_container(&entry, &v);
        } else {
            const char *s = vals[i];
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &s);
            dbus_message_iter_close_container(&entry, &v);
        }
        dbus_message_iter_close_container(&arr, &entry);
    }
    dbus_message_iter_close_container(&r, &arr);
    dbus_connection_send(conn, reply, NULL);
    dbus_message_unref(reply);
    return DBUS_HANDLER_RESULT_HANDLED;
}

/* ---------- DBusMenu ---------- */
static void append_menu_node(DBusMessageIter *parent_arr, int id, const char *label, int enabled) {
    DBusMessageIter node, props, v, children;
    dbus_message_iter_open_container(parent_arr, DBUS_TYPE_STRUCT, NULL, &node);
    dbus_message_iter_append_basic(&node, DBUS_TYPE_INT32, &id);

    dbus_message_iter_open_container(&node, DBUS_TYPE_ARRAY, "{sv}", &props);
    if (label) {
        DBusMessageIter entry, vv;
        const char *k = "label";
        dbus_message_iter_open_container(&props, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
        dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k);
        dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "s", &vv);
        dbus_message_iter_append_basic(&vv, DBUS_TYPE_STRING, &label);
        dbus_message_iter_close_container(&entry, &vv);
        dbus_message_iter_close_container(&props, &entry);
    }
    {
        DBusMessageIter entry, vv;
        const char *k = "enabled";
        dbus_bool_t b = enabled ? TRUE : FALSE;
        dbus_message_iter_open_container(&props, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
        dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k);
        dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "b", &vv);
        dbus_message_iter_append_basic(&vv, DBUS_TYPE_BOOLEAN, &b);
        dbus_message_iter_close_container(&entry, &vv);
        dbus_message_iter_close_container(&props, &entry);
    }
    dbus_message_iter_close_container(&node, &props);

    /* children variant: a(ia{sv}v) empty */
    dbus_message_iter_open_container(&node, DBUS_TYPE_VARIANT, "a(ia{sv}v)", &v);
    dbus_message_iter_open_container(&v, DBUS_TYPE_ARRAY, "(ia{sv}v)", &children);
    dbus_message_iter_close_container(&v, &children);
    dbus_message_iter_close_container(&node, &v);

    dbus_message_iter_close_container(parent_arr, &node);
}

static DBusHandlerResult handle_dbusmenu(DBusConnection *c, DBusMessage *msg, void *ud) {
    const char *member = dbus_message_get_member(msg);
    if (dbus_message_is_method_call(msg, "com.canonical.dbusmenu", "GetLayout")) {
        DBusMessageIter args;
        dbus_int32_t parent_id = 0, depth = 0;
        if (dbus_message_iter_init(msg, &args)) {
            dbus_message_iter_get_basic(&args, &parent_id);
            dbus_message_iter_next(&args);
            dbus_message_iter_get_basic(&args, &depth);
        }
        DBusMessage *reply = dbus_message_new_method_return(msg);
        DBusMessageIter r, layout, children;
        dbus_uint32_t revision = 1;
        dbus_message_iter_init_append(reply, &r);
        dbus_message_iter_append_basic(&r, DBUS_TYPE_UINT32, &revision);
        /* layout: (ia{sv}v) */
        dbus_message_iter_open_container(&r, DBUS_TYPE_STRUCT, NULL, &layout);
        dbus_int32_t root_id = 0;
        dbus_message_iter_append_basic(&layout, DBUS_TYPE_INT32, &root_id);
        DBusMessageIter props;
        dbus_message_iter_open_container(&layout, DBUS_TYPE_ARRAY, "{sv}", &props);
        dbus_message_iter_close_container(&layout, &props);
        dbus_message_iter_open_container(&layout, DBUS_TYPE_VARIANT, "a(ia{sv}v)", &children);
        DBusMessageIter arr;
        dbus_message_iter_open_container(&children, DBUS_TYPE_ARRAY, "(ia{sv}v)", &arr);
        /* children of root */
        append_menu_node(&arr, 1, "Abrir PJeOffice", 1);
        append_menu_node(&arr, 2, "Sair", 1);
        dbus_message_iter_close_container(&children, &arr);
        dbus_message_iter_close_container(&layout, &children);
        dbus_message_iter_close_container(&r, &layout);

        dbus_connection_send(conn, reply, NULL);
        dbus_message_unref(reply);
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(msg, "com.canonical.dbusmenu", "GetGroupProperties")) {
        DBusMessage *reply = dbus_message_new_method_return(msg);
        DBusMessageIter r, arr;
        dbus_message_iter_init_append(reply, &r);
        dbus_message_iter_open_container(&r, DBUS_TYPE_ARRAY, "v", &arr);
        dbus_message_iter_close_container(&r, &arr);
        dbus_connection_send(conn, reply, NULL);
        dbus_message_unref(reply);
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(msg, "com.canonical.dbusmenu", "Event")) {
        DBusMessageIter args;
        dbus_int32_t id = 0;
        const char *event = NULL;
        if (dbus_message_iter_init(msg, &args)) {
            dbus_message_iter_get_basic(&args, &id);
            dbus_message_iter_next(&args);
            dbus_message_iter_get_basic(&args, &event);
        }
        if (id == 2 && event && strcmp(event, "clicked") == 0) {
            kill(parent_pid, SIGTERM);
        }
        send_empty_reply(msg);
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(msg, "com.canonical.dbusmenu", "AboutToShow") ||
        dbus_message_is_method_call(msg, "com.canonical.dbusmenu", "AboutToShowGroup")) {
        DBusMessage *reply = dbus_message_new_method_return(msg);
        DBusMessageIter r;
        dbus_bool_t need_update = FALSE;
        dbus_message_iter_init_append(reply, &r);
        dbus_message_iter_append_basic(&r, DBUS_TYPE_BOOLEAN, &need_update);
        dbus_connection_send(conn, reply, NULL);
        dbus_message_unref(reply);
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
}

/* ---------- message routing ---------- */
static DBusHandlerResult message_handler(DBusConnection *c, DBusMessage *msg, void *user_data) {
    const char *path = dbus_message_get_path(msg);
    if (path && strcmp(path, "/StatusNotifierItem") == 0) {
        if (dbus_message_is_method_call(msg, "org.freedesktop.DBus.Properties", "Get")) {
            return handle_sni_get(msg);
        }
        if (dbus_message_is_method_call(msg, "org.freedesktop.DBus.Properties", "GetAll")) {
            return handle_sni_getall(msg);
        }
        if (dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "Activate")) {
            send_empty_reply(msg);
            return DBUS_HANDLER_RESULT_HANDLED;
        }
        if (dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "ContextMenu")) {
            send_empty_reply(msg);
            return DBUS_HANDLER_RESULT_HANDLED;
        }
        if (dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "SecondaryActivate") ||
            dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "Scroll")) {
            send_empty_reply(msg);
            return DBUS_HANDLER_RESULT_HANDLED;
        }
        return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
    }
    if (path && strcmp(path, "/MenuBar") == 0) {
        return handle_dbusmenu(c, msg, user_data);
    }
    return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
}

int main(void) {
    DBusError err;
    dbus_error_init(&err);
    conn = dbus_bus_get(DBUS_BUS_SESSION, &err);
    if (!conn) {
        fprintf(stderr, "dbus_bus_get: %s\n", err.message);
        return 1;
    }
    parent_pid = getppid();
    DBusObjectPathVTable vtable = { NULL, &message_handler, NULL, NULL, NULL, NULL };
    if (!dbus_connection_register_object_path(conn, "/StatusNotifierItem", &vtable, NULL)) {
        fprintf(stderr, "register SNI failed\n");
        return 1;
    }
    if (!dbus_connection_register_object_path(conn, "/MenuBar", &vtable, NULL)) {
        fprintf(stderr, "register menu failed\n");
        return 1;
    }
    fprintf(stderr, "unique=%s\n", dbus_bus_get_unique_name(conn));
    /* Register SNI */
    DBusMessage *msg = dbus_message_new_method_call("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierItem");
    if (msg) {
        DBusMessageIter args;
        dbus_message_iter_init_append(msg, &args);
        const char *service = dbus_bus_get_unique_name(conn);
        dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &service);
        DBusPendingCall *pending = NULL;
        if (dbus_connection_send_with_reply(conn, msg, &pending, -1)) {
            dbus_pending_call_block(pending);
            DBusMessage *reply = dbus_pending_call_steal_reply(pending);
            if (reply) {
                if (dbus_message_get_type(reply) == DBUS_MESSAGE_TYPE_ERROR) {
                    const char *emsg = NULL;
                    dbus_message_get_args(reply, NULL, DBUS_TYPE_STRING, &emsg, DBUS_TYPE_INVALID);
                    fprintf(stderr, "Register error: %s: %s\n", dbus_message_get_error_name(reply), emsg ? emsg : "(no message)");
                }
                dbus_message_unref(reply);
            }
            dbus_pending_call_unref(pending);
        }
        dbus_message_unref(msg);
    }
    while (kill(parent_pid, 0) == 0) {
        dbus_connection_read_write_dispatch(conn, 250);
    }
    dbus_connection_unref(conn);
    return 0;
}
