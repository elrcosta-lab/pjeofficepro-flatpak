#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int contains_ci(const char *haystack, const char *needle) {
    if (!haystack || !needle) return 0;
    size_t nh = strlen(haystack), nn = strlen(needle);
    if (nn == 0) return 1;
    for (size_t i = 0; i + nn <= nh; i++) {
        size_t j;
        for (j = 0; j < nn; j++) {
            char a = haystack[i+j], b = needle[j];
            if (a >= 'A' && a <= 'Z') a += 32;
            if (b >= 'A' && b <= 'Z') b += 32;
            if (a != b) break;
        }
        if (j == nn) return 1;
    }
    return 0;
}

static void hide_matching(Display *dpy, Window root) {
    Window root_ret, parent_ret;
    Window *children = NULL;
    unsigned int nchildren = 0;
    if (!XQueryTree(dpy, root, &root_ret, &parent_ret, &children, &nchildren)) return;
    for (unsigned int i = 0; i < nchildren; i++) {
        XWindowAttributes attr;
        if (XGetWindowAttributes(dpy, children[i], &attr) && attr.map_state == IsViewable) {
            char *name = NULL;
            XFetchName(dpy, children[i], &name);
            XClassHint hint;
            int has_class = XGetClassHint(dpy, children[i], &hint);
            int match = 0;
            if (name && (strcmp(name, "Java") == 0 ||
                        contains_ci(name, "pje") ||
                        contains_ci(name, "splash"))) {
                if (attr.width >= 80 && attr.height >= 80) match = 1;
            }
            if (has_class) {
                if ((hint.res_name && contains_ci(hint.res_name, "pje")) ||
                    (hint.res_class && contains_ci(hint.res_class, "pje"))) {
                    if (attr.width >= 80 && attr.height >= 80) match = 1;
                }
                if (hint.res_name) XFree(hint.res_name);
                if (hint.res_class) XFree(hint.res_class);
            }
            fprintf(stderr, "window name='%s' class='%s/%s' match=%d\n",
                    name ? name : "(null)",
                    has_class && hint.res_name ? hint.res_name : "-",
                    has_class && hint.res_class ? hint.res_class : "-",
                    match);
            if (name) XFree(name);
            if (match) {
                XUnmapWindow(dpy, children[i]);
                XFlush(dpy);
                fprintf(stderr, "  -> unmapped\n");
            }
        }
        /* recurse */
        hide_matching(dpy, children[i]);
    }
    if (children) XFree(children);
}

int main(void) {
    /* give the JVM time to create the splash */
    sleep(3);
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) return 0;
    for (int i = 0; i < 10; i++) {
        hide_matching(dpy, DefaultRootWindow(dpy));
        sleep(1);
    }
    XCloseDisplay(dpy);
    return 0;
}
