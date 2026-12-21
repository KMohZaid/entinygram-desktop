---
name: settings
description: Add, move or remove an entinyGram Desktop settings toggle or page (Entiny::Toggle, settings builder, search keywords, strings, CMake, icons). Use when a setting is added, moved, renamed or removed.
---

# settings

## the pieces

paths are under `src/fork/` unless they start with `Telegram/`.

| piece | where | role |
| --- | --- | --- |
| stored value | `config/entiny_config.{h,cpp}` | `Entiny::Toggle`, persisted boolean in `tdata/entiny_settings.json`, only `true` is written |
| rows | `settings/entiny_toggle_row.{h,cpp}` | `AddEntinyToggle`, `AddEntinyOption` |
| pages | `settings/entiny_{chats_settings,ghost_mode,protected_content,hide_clutter}.cpp` | `Build*` functions per block |
| root page | `settings/entiny_settings.cpp` | section buttons and search keywords in `BuildSections`, links in `BuildLinks` |
| strings | `Telegram/Resources/langs/lang.strings` plus `lang/{uk,ru}.strings` | see `translation` |

only booleans exist so far. a text field, list or slider needs a new control: agree on it with the user first.

## add a toggle

1. declare in `config/entiny_config.h` inside `namespace Config`, define in the `.cpp`:

```cpp
extern Toggle HideSomething;
Toggle HideSomething("hide_something");
```

2. add the row to the right `Build*` function:

```cpp
AddEntinyToggle(
	builder,
	u"entiny/hide-something"_q,
	tr::lng_entiny_hide_something(),
	::Entiny::Config::HideSomething);
```

the optional fifth argument is an `rpl::producer<bool>` that shows the row only while a parent toggle is on, as ghost mode rows do.

3. add the string in all three languages.
4. read it with `current()`; react with `value()` or `changes()`.
5. add one line to `FEATURES.md`.

## expose a stock experimental option

`AddEntinyOption(builder, id, title, kOptionName)` shows a `base::options` boolean. it needs no new toggle, only the option id visible in a header. the state is shared with settings → experimental, lives in `tdata/experimental_options.json`, and experimental's reset clears it.

## add a page

1. new `settings/entiny_<page>.{h,cpp}`: a `Section<>` class and a `BuildHelper` with `.id`, `.parentId = EntinyId()`, `.title`, `.icon`; export `Type Entiny<Page>Id()`.
2. add the section button with `.keywords` in `BuildSections`.
3. list both files in `Telegram/CMakeLists.txt`.
4. icon: add the name to `scripts/icons.mjs`, run `bun run icons`, declare it in `settings/entiny_settings.style`.

## row descriptions and rich rows

`AddEntinyToggle` and `AddEntinyOption` show a mobile-style row (title, description, switch) when `settings/row-descriptions/*.json` has an entry for the row id. the entry holds `en`, `uk` and `ru` text. run `bun run descriptions` after editing: it rewrites the `lng_entiny_desc_*` lines in the three strings files and `settings/entiny_row_descriptions.cpp`. never edit those by hand. without an entry the row stays a plain stock row.

`AddEntinySectionRow` (icon, description, arrow) opens a section, `AddEntinyExpandable` is a master switch with a count badge and checkbox children that keep their row ids for search.

## rules

| rule | why |
| --- | --- |
| default off | with the toggle off nothing changes |
| never rename a toggle key or a row id | stored settings and search entries use them |
| noun labels on the hide pages | the page already says "hide" |
| entinyGram icons only inside entinyGram settings | stock screens keep stock icons |

## remove a setting

remove the toggle, row, strings in all three languages, hooks and the `FEATURES.md` line in the same change. search the stack for the symbol first: patches that still call it will not compile.
