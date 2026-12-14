# Building on Debian 13

Install the build dependencies from the repository root:

```sh
grep -v '^#' docs/debian-13-packages.txt | xargs sudo apt-get install --no-install-recommends
```

Then download, verify and extract the upstream sources. A git checkout already has the trees under `src/`, and the script leaves existing trees alone.

```sh
python3 tools/fetch_sources.py
```

## Packages to keep out of the list

The desktop builds its own GLib, GTK, Pango, ATK, libxml2 and the other libraries under `src/`. Do not add Debian's development packages for those to the list, or any package that depends on them, such as `libdbus-glib-1-dev`. A build could then pick up Debian's headers instead of the ones in this repository.

## Dependencies Debian 13 does not have

GNOME 2.10 components refer to these libraries, and Debian 13 has no development package for them.

| Library          | Referred to by                                                      |
|------------------|---------------------------------------------------------------------|
| HAL              | gnome-utils, gnome-vfs, gnome-volume-manager and nautilus-cd-burner |
| Howl             | gnome-games, gnome-vfs and gnomemeeting                             |
| libgnomecups     | libgnomeprint                                                       |
| PWLib, OpenH323  | gnomemeeting                                                        |
| libcroco         | librsvg                                                             |
| libmusicbrainz 2 | gst-plugins                                                         |
| Mozilla Gecko    | epiphany, librsvg, totem and yelp                                   |
| Python 2         | pygtk                                                               |
