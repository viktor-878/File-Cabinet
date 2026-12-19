#ifndef FM_STATE_H
#define FM_STATE_H

#include <limits.h>
#include <stdbool.h>
#include <Xm/Xm.h>
#include "types.h"

/* True when running as the desktop window (--desktop): current_path is then
 * the desktop folder and never changes. */
extern Boolean desktop_mode;

/* True when running as a file-selection dialog (--dialog --open/--save),
 * e.g. on behalf of another application. See filepicker.h. */
extern Boolean dialog_mode;
/* Only meaningful when dialog_mode is True: True picks a name to save as,
 * False picks an existing file to open. */
extern Boolean dialog_save_mode;

/* Dialog window title; defaults to "Open File" / "Save File" if left empty. */
extern char dialog_title[256];
/* Save mode's initial file name (defaults to "Untitled" if left empty). */
extern char dialog_default_name[256];

/* The action bar's widgets while in dialog mode (NULL otherwise, or NULL for
 * dialogNameText outside Save mode). See filepicker.c. */
extern Widget dialogNameText;
extern Widget dialogActionButton;

/* Current directory */
extern char current_path[PATH_MAX];

/* Widgets shared across modules */
extern Widget toplevel_widget;
extern Widget breadcrumbRow;
extern Widget gridContainer;
extern Widget canvas_popup_menu_w;
extern Widget item_popup_menu;
extern Widget statusLabel;
extern Widget scrolledWindowFrame;

/* Selection */
extern char selected_node_name[256];

/* Cut/copy clipboard */
extern char    source_move_path[PATH_MAX];
extern Boolean is_moving_file;
extern Boolean is_copying_file;

/* View settings */
extern int     last_item_count;
extern Boolean use_icon_view;
extern Boolean show_hidden;

/* Built-in icons */
extern Pixmap iconFolder, iconFolderMask;
extern Pixmap iconFolderBig, iconFolderBigMask;
extern Pixmap iconFile, iconFileMask;
extern Pixmap iconComputer, iconComputerMask;
extern Pixmap iconUp, iconUpMask;

extern Boolean iconFolderValid;
extern Boolean iconFolderBigValid;
extern Boolean iconFileValid;
extern Boolean iconComputerValid;
extern Boolean iconUpValid;

/* Current directory listing */
extern FileItem *g_items;
extern int       g_item_count;

#endif /* FM_STATE_H */
