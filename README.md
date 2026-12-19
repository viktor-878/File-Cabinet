# File-Cabinet

A Motif (XmContainer / XmIconGadget) file manager, packaged as a
`.deskapp` bundle and built on libYekara's bundle, entry-parser and gzi
image systems.

## Usage

```
filecabinet                          file manager window (starts in the cwd)
filecabinet --desktop                desktop window (wallpaper + desktop folder icons)
filecabinet --dialog --open [DIR]    file-selection dialog: pick an existing file
filecabinet --dialog --save [DIR]    file-selection dialog: pick a name to save as
```

### Dialog mode

`--dialog --open` and `--dialog --save` turn File Cabinet into a file
chooser that another program can invoke, similar to how Nautilus can act
as the backend for a GTK file-selection dialog. The same browser UI is
reused, with a bottom action bar added:

- An **Open** / **Save** button, and a **Cancel** button.
- In Save mode, a **Name** field (pre-filled with `--filename`'s value, or
  `Untitled` if not given). Double-clicking a file in the list copies its
  name into the field, so it's easy to pick a name based on something
  already there.
- In Open mode, the Open button stays disabled until a regular file is
  selected (folders, including `.deskapp` bundles, are only something to
  navigate into).
- `Return` confirms (from the grid, or from the Name field); `Escape`, the
  Cancel button, or the window's own close button all cancel.

**Exit status / output contract**, meant for scripting:

- On success, the chosen file's absolute path is printed to stdout as a
  single line, and the process exits with status `0`.
- On cancel (Cancel button, Escape, File > Exit, or closing the window),
  nothing is printed to stdout, and the process exits with status `1`.

Example, from a shell script:

```sh
path=$(filecabinet --dialog --open "$HOME/Documents" --title "Choose a file to import")
if [ $? -eq 0 ]; then
    echo "You picked: $path"
else
    echo "Cancelled."
fi
```

```sh
path=$(filecabinet --dialog --save --filename "report.pdf" --title "Save report as")
```

Optional flags for dialog mode:

| Flag            | Meaning                                                             |
|-----------------|----------------------------------------------------------------------|
| `DIR` (positional) | Starting folder (defaults to the working directory if omitted/invalid) |
| `--title TEXT`  | Window title (defaults to "Open File" / "Save File")                 |
| `--filename NAME` | Save mode's initial file name (defaults to "Untitled")             |
