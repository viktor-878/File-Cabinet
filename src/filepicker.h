#ifndef FM_FILEPICKER_H
#define FM_FILEPICKER_H

#include <Xm/Xm.h>

/*
 * Turns the main window into a file-selection dialog ("--dialog --open" or
 * "--dialog --save"), similar in spirit to Nautilus acting as a GTK file
 * chooser: the same browser is reused, with a bottom action bar added
 * (Cancel / Open or Save, plus a Name field in Save mode).
 *
 * On success the chosen absolute path is printed to stdout (one line) and
 * the process exits 0. If the user cancels, nothing is printed and the
 * process exits 1 - so a caller just needs to check the exit status and,
 * on success, read the path from stdout.
 */

/* Builds the bottom action bar and attaches it to the bottom of `parent`
 * (the main window's outer Form). Only call this when dialog_mode is set.
 * Also wires `parent`'s XmNdefaultButton/XmNcancelButton so Return/Escape
 * do the right thing regardless of which child widget has focus. */
Widget build_dialog_action_bar(Widget parent);

/* Called after the grid selection changes (see callbacks.c) so the action
 * bar can react: enables the Open button once a file is selected, or fills
 * in the Name field in Save mode. No-op outside dialog_mode. */
void dialog_on_selection_changed(void);

/* Called by activate_item() (nav.c) instead of opening a regular file when
 * dialog_mode is set: confirms the dialog in Open mode, or just fills in
 * the Name field in Save mode (matching double-click behaviour in most
 * save dialogs). */
void dialog_activate_file(const char *name);

/* Prints `path` and exits 0. Never returns. */
void dialog_finish(const char *path);

/* Exits 1 with no output (the user cancelled). Never returns. */
void dialog_cancel(void);

/* XmNactivateCallback for the Cancel button, and the WM_DELETE_WINDOW
 * protocol callback for the toplevel shell in dialog mode; both cancel. */
void dialog_cancel_cb(Widget w, XtPointer client_data, XtPointer call_data);
void dialog_wm_close_cb(Widget w, XtPointer client_data, XtPointer call_data);

#endif /* FM_FILEPICKER_H */
