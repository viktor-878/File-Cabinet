/*
 * Motif file manager (XmContainer / XmIconGadget version).
 * Uses libYekara's bundle, entry parser, and gzi image systems.
 *
 *   filecabinet                    file manager window (starts in the cwd)
 *   filecabinet --desktop          desktop window (wallpaper + desktop folder icons)
 *   filecabinet --dialog --open [DIR]   file-selection dialog (pick an existing file)
 *   filecabinet --dialog --save [DIR]   file-selection dialog (pick a name to save as)
 *
 * Dialog mode turns the browser into a file chooser for another program to
 * invoke, the way Nautilus can act as a GTK file-chooser backend: on success
 * the chosen absolute path is printed to stdout (one line) and the process
 * exits 0; if the user cancels, nothing is printed and it exits 1. See
 * filepicker.h for the "--title"/"--filename" options and details.
 */

#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include "desktop_prefs.h"
#include <Xm/Xm.h>
#include <Xm/AtomMgr.h>
#include <Xm/Protocols.h>
#include <X11/Xlib.h>
#include <X11/Xproto.h>

#include <Yk/style.h>
#include <Yk/window.h>

#include "desktop.h"
#include "filepicker.h"
#include "icons.h"
#include "nav.h"
#include "state.h"
#include "ui.h"
#include "view.h"

static int (*prev_x_error_handler)(Display *, XErrorEvent *) = NULL;

/* Ignore BadWindow on GetProperty (windows can vanish under us). */
static int tolerant_x_error_handler(Display *dpy, XErrorEvent *ev)
{
    if (ev->error_code == BadWindow && ev->request_code == X_GetProperty)
        return 0;
    return prev_x_error_handler ? prev_x_error_handler(dpy, ev) : 0;
}

/* Removes "--desktop" from argv (before Xt sees it); returns True if present. */
static Boolean take_desktop_flag(int *argc, char **argv)
{
    Boolean found = False;

    for (int i = 1; i < *argc; i++) {
        if (strcmp(argv[i], "--desktop") != 0)
            continue;
	    
        memmove(&argv[i], &argv[i + 1], (size_t)(*argc - i) * sizeof(char *));
        (*argc)--;
        i--;
        found = True;
    }
    return found;
}

/*
 * "--dialog" always comes with a required mode, "--open" or "--save" right
 * after it (e.g. "filecabinet --dialog --open"); both are removed from argv.
 * dialog_save_mode (state.h) is set as a side effect.
 */
static Boolean take_dialog_flag(int *argc, char **argv)
{
    Boolean found = False;

    for (int i = 1; i < *argc; i++) {
        if (strcmp(argv[i], "--dialog") != 0)
            continue;

        /* remove "--dialog" itself */
        memmove(&argv[i], &argv[i + 1], (size_t)(*argc - i) * sizeof(char *));
        (*argc)--;

        if (i < *argc && strcmp(argv[i], "--open") == 0) {
            dialog_save_mode = False;
        } else if (i < *argc && strcmp(argv[i], "--save") == 0) {
            dialog_save_mode = True;
        } else {
            fprintf(stderr, "filecabinet: --dialog requires --open or --save\n");
            exit(2);
        }
        /* remove the mode flag too */
        memmove(&argv[i], &argv[i + 1], (size_t)(*argc - i) * sizeof(char *));
        (*argc)--;

        i--;
        found = True;
    }
    return found;
}

/*
 * Pulls "flag VALUE" out of argv (e.g. "--title", "--filename"), copying
 * VALUE into out. Both tokens are removed from argv.
 */
static Boolean take_string_flag(int *argc, char **argv, const char *flag,
                                char *out, size_t out_n)
{
    for (int i = 1; i < *argc; i++) {
        if (strcmp(argv[i], flag) != 0)
            continue;

        if (i + 1 >= *argc) {
            fprintf(stderr, "filecabinet: %s requires an argument\n", flag);
            exit(2);
        }

        snprintf(out, out_n, "%s", argv[i + 1]);
        memmove(&argv[i], &argv[i + 2], (size_t)(*argc - i - 2 + 1) * sizeof(char *));
        *argc -= 2;
        return True;
    }
    return False;
}

static Boolean take_desktopprefs_flag(int *argc, char **argv)
{
    Boolean found = False;

    for (int i = 1; i < *argc; i++) {
        if (strcmp(argv[i], "--desktop-prefs") != 0)
            continue;
        memmove(&argv[i], &argv[i + 1], (size_t)(*argc - i) * sizeof(char *));
        (*argc)--;
        i--;
        found = True;
    }
    return found;
}

int main(int argc, char **argv)
{
    XtAppContext app;
    Widget toplevel;

    desktop_mode = take_desktop_flag(&argc, argv);
    dialog_mode = take_dialog_flag(&argc, argv);
    Boolean open_deskprefs = take_desktopprefs_flag(&argc, argv);

    if (dialog_mode) {
        take_string_flag(&argc, argv, "--title", dialog_title, sizeof(dialog_title));
        take_string_flag(&argc, argv, "--filename", dialog_default_name, sizeof(dialog_default_name));

        if (dialog_title[0] == '\0')
            snprintf(dialog_title, sizeof(dialog_title), "%s", dialog_save_mode ? "Save File" : "Open File");
        if (dialog_save_mode && dialog_default_name[0] == '\0')
            snprintf(dialog_default_name, sizeof(dialog_default_name), "Untitled");
    }

    if (desktop_mode) {
        if (desktop_resolve_dir(current_path, sizeof(current_path)) != 0)
            return 1;
    } else {
        /* A dialog can be pointed at a starting folder: "filecabinet --dialog
         * --open /some/dir". Falls back to the working directory otherwise,
         * same as a normal window. */
        Boolean used_start_dir = False;

        if (dialog_mode && argc > 1 && argv[1][0] != '-') {
            snprintf(current_path, sizeof(current_path), "%s", argv[1]);
            used_start_dir = True;
        } else if (getcwd(current_path, sizeof(current_path)) == NULL) {
            strcpy(current_path, "/");
        }

        char r[PATH_MAX];
        if (realpath(current_path, r)) {
            snprintf(current_path, sizeof(current_path), "%s", r);
        } else if (used_start_dir) {
            /* bad starting folder: fall back to the working directory */
            if (getcwd(current_path, sizeof(current_path)) == NULL)
                strcpy(current_path, "/");
            if (realpath(current_path, r))
                snprintf(current_path, sizeof(current_path), "%s", r);
        }
        history_push(current_path);
    }

    signal(SIGCHLD, SIG_IGN);

    /* Branch initialization based on mode so desktop gets its own class */
    YkResourceSysInit(toplevel);

if (open_deskprefs) {
    toplevel = YkInitWindow(&app, "YeKaraPreferences", &argc, argv);
} else if (desktop_mode) {
    toplevel = YkInitWindow(&app, "YeKaraDesktop", &argc, argv);
} else {
    toplevel = YkInitWindow(&app, "FileCabinet", &argc, argv);
}

    

    toplevel_widget = toplevel;
    prev_x_error_handler = XSetErrorHandler(tolerant_x_error_handler);

    YkResourceSysInit(toplevel);

    YkResourceSysInit(toplevel);

if (open_deskprefs) {
    desktop_prefs_dialog(toplevel);

} else if (desktop_mode) {
    desktop_build_ui(toplevel);
    init_icons(gridContainer);
    desktop_render();
    desktop_realize(toplevel);

} else {
    XtVaSetValues(toplevel,
        XmNtitle, dialog_mode ? dialog_title : "File Cabinet",
        XmNwidth, 760,
        XmNheight, 520,
        NULL);

    if (dialog_mode) {
        /* The window-manager close button cancels the dialog instead of
         * silently tearing down the shell (which could leave a caller
         * waiting on stdout forever). */
        XtVaSetValues(toplevel, XmNdeleteResponse, XmDO_NOTHING, NULL);
        XmAddWMProtocolCallback(toplevel,
                                XmInternAtom(XtDisplay(toplevel), "WM_DELETE_WINDOW", False),
                                dialog_wm_close_cb, NULL);
    }

    build_main_ui(toplevel);

    init_icons(gridContainer);
    render_view();

    XtRealizeWidget(toplevel);
}

XtAppMainLoop(app);

    return 0;
}
