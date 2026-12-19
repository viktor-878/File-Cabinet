#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>

#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Label.h>
#include <Xm/TextF.h>
#include <Xm/PushB.h>
#include <Xm/MessageB.h>

#include "filepicker.h"
#include "dialogs.h"
#include "entries.h"
#include "state.h"
#include "util.h"

/* ---- finishing up -------------------------------------------------------- */

void dialog_finish(const char *path)
{
    printf("%s\n", path);
    fflush(stdout);
    exit(0);
}

void dialog_cancel(void)
{
    exit(1);
}

void dialog_cancel_cb(Widget w, XtPointer client_data, XtPointer call_data)
{
    dialog_cancel();
}

void dialog_wm_close_cb(Widget w, XtPointer client_data, XtPointer call_data)
{
    dialog_cancel();
}

/* ---- Save mode: "replace existing file?" prompt -------------------------- */

static void overwrite_ok_cb(Widget w, XtPointer client_data, XtPointer call_data)
{
    /* client_data is a strdup'd path, freed by free_payload_destroy_cb below;
     * dialog_finish() exits before we'd get back here, so no leak either way. */
    dialog_finish((const char *)client_data);
}

static void overwrite_cancel_cb(Widget w, XtPointer client_data, XtPointer call_data)
{
    Widget shell = XtParent(w);
    XtDestroyWidget(XtIsShell(shell) ? shell : w);
}

static void confirm_overwrite(const char *path)
{
    char message[PATH_MAX + 64];
    snprintf(message, sizeof(message),
             "\"%s\" already exists.\nDo you want to replace it?", path);

    Arg args[3];
    int n = 0;

    XmString msgStr = XmStringCreateLocalized(message);
    XtSetArg(args[n], XmNmessageString, msgStr); n++;
    XtSetArg(args[n], XmNautoUnmanage, False); n++;
    XtSetArg(args[n], XmNdialogStyle, XmDIALOG_PRIMARY_APPLICATION_MODAL); n++;

    Widget dialog = XmCreateQuestionDialog(toplevel_widget, "overwriteConfirmDialog", args, n);
    XmStringFree(msgStr);

    XtUnmanageChild(XmMessageBoxGetChild(dialog, XmDIALOG_HELP_BUTTON));

    char *copy = strdup(path);
    XtAddCallback(dialog, XmNokCallback, overwrite_ok_cb, (XtPointer)copy);
    if (copy)
        XtAddCallback(dialog, XmNdestroyCallback, free_payload_destroy_cb, copy);
    XtAddCallback(dialog, XmNcancelCallback, overwrite_cancel_cb, NULL);
    XtManageChild(dialog);
}

/* ---- confirming the dialog ------------------------------------------------ */

static void dialog_confirm_cb(Widget w, XtPointer client_data, XtPointer call_data)
{
    char full[PATH_MAX * 2];

    if (dialog_save_mode) {
        char *name = dialogNameText ? XmTextFieldGetString(dialogNameText) : NULL;

        if (!name || name[0] == '\0') {
            if (name) XtFree(name);
            show_error_dialog(toplevel_widget, "Please enter a file name.");
            return;
        }
        if (strchr(name, '/') || !strcmp(name, ".") || !strcmp(name, "..")) {
            XtFree(name);
            show_error_dialog(toplevel_widget, "Invalid file name.");
            return;
        }

        join_path(full, sizeof(full), current_path, name);
        XtFree(name);

        struct stat st;
        if (stat(full, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                show_error_dialog(toplevel_widget, "That name is a folder; choose a different name.");
                return;
            }
            confirm_overwrite(full);
            return;
        }

        dialog_finish(full);
    } else {
        if (selected_node_name[0] == '\0' || strcmp(selected_node_name, "..") == 0)
            return;

        join_path(full, sizeof(full), current_path, selected_node_name);

        struct stat st;
        if (stat(full, &st) != 0 || S_ISDIR(st.st_mode))
            return;

        dialog_finish(full);
    }
}

/* ---- the action bar -------------------------------------------------------- */

Widget build_dialog_action_bar(Widget parent)
{
    Widget bar = XmCreateForm(parent, "dialogActionBar", NULL, 0);
    XtVaSetValues(bar,
        XmNleftAttachment,   XmATTACH_FORM,
        XmNrightAttachment,  XmATTACH_FORM,
        XmNbottomAttachment, XmATTACH_FORM,
        XmNmarginWidth,      8,
        XmNmarginHeight,     6,
        XmNshadowType,       XmSHADOW_OUT,
        XmNshadowThickness,  1,
        NULL);

    XmString cancelStr = XmStringCreateLocalized("Cancel");
    Widget cancelBtn = XtVaCreateManagedWidget("cancelButton", xmPushButtonWidgetClass, bar,
        XmNlabelString,      cancelStr,
        XmNrightAttachment,  XmATTACH_FORM,
        XmNtopAttachment,    XmATTACH_FORM,
        XmNbottomAttachment, XmATTACH_FORM,
        NULL);
    XmStringFree(cancelStr);
    XtAddCallback(cancelBtn, XmNactivateCallback, dialog_cancel_cb, NULL);

    XmString actionStr = XmStringCreateLocalized(dialog_save_mode ? "Save" : "Open");
    Widget actionBtn = XtVaCreateManagedWidget("dialogActionButton", xmPushButtonWidgetClass, bar,
        XmNlabelString,      actionStr,
        XmNrightAttachment,  XmATTACH_WIDGET,
        XmNrightWidget,      cancelBtn,
        XmNrightOffset,      8,
        XmNtopAttachment,    XmATTACH_FORM,
        XmNbottomAttachment, XmATTACH_FORM,
        /* Open mode starts with nothing selected; Save mode always has a
         * (possibly default) name to use. */
        XmNsensitive,        dialog_save_mode ? True : False,
        NULL);
    XmStringFree(actionStr);
    XtAddCallback(actionBtn, XmNactivateCallback, dialog_confirm_cb, NULL);

    dialogActionButton = actionBtn;

    if (dialog_save_mode) {
        Widget nameLabel = XtVaCreateManagedWidget("Name:", xmLabelWidgetClass, bar,
            XmNleftAttachment,   XmATTACH_FORM,
            XmNtopAttachment,    XmATTACH_FORM,
            XmNbottomAttachment, XmATTACH_FORM,
            NULL);

        Widget nameText = XtVaCreateManagedWidget("dialogNameText", xmTextFieldWidgetClass, bar,
            XmNleftAttachment,   XmATTACH_WIDGET,
            XmNleftWidget,       nameLabel,
            XmNleftOffset,       8,
            XmNrightAttachment,  XmATTACH_WIDGET,
            XmNrightWidget,      actionBtn,
            XmNrightOffset,      16,
            XmNtopAttachment,    XmATTACH_FORM,
            XmNbottomAttachment, XmATTACH_FORM,
            NULL);

        XmTextFieldSetString(nameText, dialog_default_name);
        XmTextFieldSetSelection(nameText, 0, (XmTextPosition)strlen(dialog_default_name), CurrentTime);
        XmProcessTraversal(nameText, XmTRAVERSE_CURRENT);

        dialogNameText = nameText;
    }

    /* Makes Return activate actionBtn (e.g. from the Name field) and Escape
     * activate cancelBtn, no matter which descendant widget has focus - the
     * same BulletinBoard mechanism the Prompt/Question dialogs rely on. */
    XtVaSetValues(parent, XmNdefaultButton, actionBtn, XmNcancelButton, cancelBtn, NULL);

    XtManageChild(bar);
    return bar;
}

/* ---- reacting to selection changes ---------------------------------------- */

void dialog_on_selection_changed(void)
{
    if (!dialog_mode)
        return;

    if (selected_node_name[0] == '\0' || strcmp(selected_node_name, "..") == 0) {
        if (!dialog_save_mode && dialogActionButton)
            XtVaSetValues(dialogActionButton, XmNsensitive, False, NULL);
        return;
    }

    char full[PATH_MAX * 2];
    join_path(full, sizeof(full), current_path, selected_node_name);

    struct stat st;
    Boolean is_file = (stat(full, &st) == 0 && !S_ISDIR(st.st_mode));

    if (dialog_save_mode) {
        if (is_file && dialogNameText)
            XmTextFieldSetString(dialogNameText, selected_node_name);
    } else if (dialogActionButton) {
        XtVaSetValues(dialogActionButton, XmNsensitive, is_file, NULL);
    }
}

void dialog_activate_file(const char *name)
{
    if (dialog_save_mode) {
        if (dialogNameText)
            XmTextFieldSetString(dialogNameText, (char *)name);
    } else {
        char full[PATH_MAX * 2];
        join_path(full, sizeof(full), current_path, name);
        dialog_finish(full);
    }
}
