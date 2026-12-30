#include <dbus/dbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

static DBusConnection *conn;
static pid_t parent_pid;

static void send_empty_reply(DBusMessage *msg) {
    DBusMessage *reply = dbus_message_new_method_return(msg);
    dbus_connection_send(conn, reply, NULL);
    dbus_message_unref(reply);
}

static DBusHandlerResult message_handler(DBusConnection *c, DBusMessage *msg, void *user_data) {
    const char *path = dbus_message_get_path(msg);
    if (!path || strcmp(path, "/StatusNotifierItem") != 0) {
        return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
    }
    if (dbus_message_is_method_call(msg, "org.freedesktop.DBus.Properties", "Get")) {
        DBusMessageIter args;
        const char *prop = NULL;
        if (dbus_message_iter_init(msg, &args)) {
            /* skip interface */
            dbus_message_iter_next(&args);
            dbus_message_iter_get_basic(&args, &prop);
        }
        DBusMessage *reply = dbus_message_new_method_return(msg);
        DBusMessageIter r, v;
        dbus_message_iter_init_append(reply, &r);
        if (prop && strcmp(prop, "IconName") == 0) {
            const char *icon = "application-x-executable";
            dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &icon);
            dbus_message_iter_close_container(&r, &v);
        } else if (prop && strcmp(prop, "Id") == 0) {
            const char *id = "pjeoffice";
            dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &id);
            dbus_message_iter_close_container(&r, &v);
        } else if (prop && strcmp(prop, "Title") == 0) {
            const char *t = "PJeOffice Pro";
            dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &t);
            dbus_message_iter_close_container(&r, &v);
        } else if (prop && strcmp(prop, "Status") == 0) {
            const char *st = "Active";
            dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &st);
            dbus_message_iter_close_container(&r, &v);
        } else if (prop && strcmp(prop, "Category") == 0) {
            const char *cat = "ApplicationStatus";
            dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &cat);
            dbus_message_iter_close_container(&r, &v);
        } else if (prop && strcmp(prop, "ItemIsMenu") == 0) {
            dbus_bool_t b = FALSE;
            dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "b", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_BOOLEAN, &b);
            dbus_message_iter_close_container(&r, &v);
        } else {
            /* default empty string */
            const char *empty = "";
            dbus_message_iter_open_container(&r, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &empty);
            dbus_message_iter_close_container(&r, &v);
        }
        dbus_connection_send(conn, reply, NULL);
        dbus_message_unref(reply);
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(msg, "org.freedesktop.DBus.Properties", "GetAll")) {
        DBusMessage *reply = dbus_message_new_method_return(msg);
        DBusMessageIter r, arr;
        dbus_message_iter_init_append(reply, &r);
        dbus_message_iter_open_container(&r, DBUS_TYPE_ARRAY, "{sv}", &arr);

        const char *pairs[][2] = {
            {"Category", "ApplicationStatus"},
            {"Id", "pjeoffice"},
            {"Title", "PJeOffice Pro"},
            {"Status", "Active"},
            {"IconName", "application-x-executable"},
            {"IconAccessibleDesc", "PJeOffice Pro"},
            {"OverlayIconName", ""},
            {"AttentionIconName", ""},
        };
        for (int i = 0; i < 8; i++) {
            DBusMessageIter entry, v;
            dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
            const char *k = pairs[i][0];
            dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k);
            const char *val = pairs[i][1];
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "s", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &val);
            dbus_message_iter_close_container(&entry, &v);
            dbus_message_iter_close_container(&arr, &entry);
        }
        /* ItemIsMenu (bool) */
        {
            DBusMessageIter entry, v;
            const char *k = "ItemIsMenu";
            dbus_bool_t b = FALSE;
            dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
            dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k);
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "b", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_BOOLEAN, &b);
            dbus_message_iter_close_container(&entry, &v);
            dbus_message_iter_close_container(&arr, &entry);
        }
        /* WindowId (uint32) */
        {
            DBusMessageIter entry, v;
            const char *k = "WindowId";
            dbus_uint32_t u = 0;
            dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
            dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k);
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "u", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_UINT32, &u);
            dbus_message_iter_close_container(&entry, &v);
            dbus_message_iter_close_container(&arr, &entry);
        }
        /* Menu (object path) */
        {
            DBusMessageIter entry, v;
            const char *k = "Menu";
            const char *p = "/";
            dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
            dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k);
            dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "o", &v);
            dbus_message_iter_append_basic(&v, DBUS_TYPE_OBJECT_PATH, &p);
            dbus_message_iter_close_container(&entry, &v);
            dbus_message_iter_close_container(&arr, &entry);
        }

        dbus_message_iter_close_container(&r, &arr);
        dbus_connection_send(conn, reply, NULL);
        dbus_message_unref(reply);
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "Activate") ||
        dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "ContextMenu") ||
        dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "SecondaryActivate") ||
        dbus_message_is_method_call(msg, "org.kde.StatusNotifierItem", "Scroll")) {
        send_empty_reply(msg);
        return DBUS_HANDLER_RESULT_HANDLED;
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
        fprintf(stderr, "register_object_path failed\n");
        return 1;
    }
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
